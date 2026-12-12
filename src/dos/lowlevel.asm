; Low-level helpers: DOS file calls, the script compare opcodes, drawing
; text with the BIOS font, mouse, timer, keyboard, the Ctrl-Break and
; critical-error handlers, and video mode: CS:DA66-DCE1.
; Hand-written assembly (MASM 5.0).  Names are provisional.

	TITLE	lowlevel.asm
	NAME	LOWLEVEL

_TEXT	SEGMENT  WORD PUBLIC 'CODE'
_TEXT	ENDS
_DATA	SEGMENT  WORD PUBLIC 'DATA'
_DATA	ENDS
CONST	SEGMENT  WORD PUBLIC 'CONST'
CONST	ENDS
_BSS	SEGMENT  WORD PUBLIC 'BSS'
_BSS	ENDS
DGROUP	GROUP	CONST, _BSS, _DATA
	ASSUME  CS: _TEXT, DS: DGROUP, SS: DGROUP
EXTRN	_clear_slots:NEAR
EXTRN	_jcc_ops:BYTE		; jz, jnz, jl, jge
EXTRN	_link_state:BYTE
EXTRN	_mouse_buttons:WORD
EXTRN	_mouse_poll_fn:WORD
EXTRN	_mouse_x:WORD
EXTRN	_mouse_y:WORD
EXTRN	_old_int1b:DWORD
EXTRN	_old_int24:DWORD
EXTRN	_res_error:WORD
EXTRN	_text_back:WORD
EXTRN	_text_colors:BYTE	; 4 pixel colours for 2-bit font pairs
EXTRN	_text_stride:WORD

_TEXT	SEGMENT

BIOS_FONT_SEG	EQU	0F000h		; 8x8 font in the PC BIOS ROM
BIOS_FONT	EQU	0FA6Eh

; file_skip(int handle, long distance): seek from the current position
	PUBLIC	_file_skip
_file_skip	PROC NEAR
	push	bp
	mov	bp,sp
	mov	ax,4201h
	mov	bx,WORD PTR [bp+4]
	mov	dx,WORD PTR [bp+6]
	mov	cx,WORD PTR [bp+8]
	int	21h
	pop	bp
	ret
_file_skip	ENDP

; int file_read(int handle, char far *buf, unsigned n)
	PUBLIC	_file_read
_file_read	PROC NEAR
	push	bp
	mov	bp,sp
	push	ds
	mov	ah,3Fh
	mov	bx,WORD PTR [bp+4]
	lds	dx,DWORD PTR [bp+6]
	mov	cx,WORD PTR [bp+0Ah]
	int	21h
	pop	ds
	pop	bp
	ret
_file_read	ENDP

; int file_write(int handle, char far *buf, unsigned n)
	PUBLIC	_file_write
_file_write	PROC NEAR
	push	bp
	mov	bp,sp
	push	ds
	mov	ah,40h
	mov	bx,WORD PTR [bp+4]
	lds	dx,DWORD PTR [bp+6]
	mov	cx,WORD PTR [bp+0Ah]
	int	21h
	pop	ds
	pop	bp
	ret
_file_write	ENDP

; Script compare of a link-state byte with a constant.  The opcode byte
; (5-8 = eq, ne, lt, ge) picks the conditional jump, which is written into
; the code below.  Returns the address of the next script op: past the
; branch distance if the test holds, else at the branch target.
;	op+0 opcode, op+1 state index (word), op+3 value, op+4 skip
	PUBLIC	_script_cmp
_script_cmp	PROC NEAR
	push	bp
	mov	bp,sp
	push	si
	mov	si,WORD PTR [bp+4]
	mov	al,BYTE PTR [si]
	sub	al,5
	mov	bx,OFFSET DGROUP:_jcc_ops
	xlat
	mov	BYTE PTR cs:cmp_jcc,al
	mov	bl,BYTE PTR [si+3]
	mov	cx,WORD PTR [si+4]
	mov	ax,si
	mov	si,WORD PTR [si+1]
	cmp	BYTE PTR _link_state[si],bl
	jmp	SHORT cmp_jcc		; flush the prefetch queue
cmp_jcc:
	je	cmp_true
	add	ax,cx
	add	ax,4
	jmp	SHORT cmp_done
cmp_true:
	add	ax,6
cmp_done:
	pop	si
	pop	bp
	ret
_script_cmp	ENDP

; The same, comparing two link-state bytes (opcodes 9-12).
;	op+0 opcode, op+1 state index, op+3 state index, op+5 skip
	PUBLIC	_script_test
_script_test	PROC NEAR
	push	bp
	mov	bp,sp
	push	si
	mov	si,WORD PTR [bp+4]
	mov	al,BYTE PTR [si]
	sub	al,9
	mov	bx,OFFSET DGROUP:_jcc_ops
	xlat
	mov	BYTE PTR cs:test_jcc,al
	mov	bx,WORD PTR [si+3]
	mov	bl,BYTE PTR _link_state[bx]
	mov	cx,WORD PTR [si+5]
	mov	ax,si
	mov	si,WORD PTR [si+1]
	cmp	BYTE PTR _link_state[si],bl
	jmp	SHORT test_jcc
test_jcc:
	je	test_true
	add	ax,cx
	add	ax,5
	jmp	SHORT test_done
test_true:
	add	ax,7
test_done:
	pop	si
	pop	bp
	ret
_script_test	ENDP

; draw_text(int x, int y, char *s, char far *buf, int stride)
; Draws s in the BIOS 8x8 font into a 4-pixels-per-byte buffer (x in
; pixels, even).  Each font byte becomes 4 bytes of 2-pixel pairs coloured
; through text_colors.
	PUBLIC	_draw_text
_draw_text	PROC NEAR
	push	bp
	mov	bp,sp
	push	si
	push	di
	mov	ax,WORD PTR [bp+0Ch]
	mov	es,ax
	mov	di,WORD PTR [bp+0Ah]
	mov	ax,WORD PTR [bp+0Eh]
	mul	WORD PTR [bp+6]
	mov	cx,WORD PTR [bp+4]
	shr	cx,1
	add	ax,cx
	add	di,ax
	mov	ax,WORD PTR [bp+0Eh]
	sub	ax,4
	mov	WORD PTR _text_stride,ax	; to the next row of the glyph
	add	ax,4
	shl	ax,1
	shl	ax,1
	shl	ax,1
	sub	ax,4
	mov	WORD PTR _text_back,ax	; from below a glyph to the next
	mov	ax,BIOS_FONT_SEG
	mov	ds,ax
	mov	dx,WORD PTR [bp+8]
next_char:
	mov	bx,dx
	inc	dx
	sub	ax,ax
	mov	al,BYTE PTR ss:[bx]
	shl	ax,1
	je	text_end
	shl	ax,1
	shl	ax,1
	add	ax,BIOS_FONT
	mov	si,ax
	mov	cx,8
	mov	bx,OFFSET DGROUP:_text_colors
next_row:
	lodsb
	mov	ah,al
	sub	al,al
	rol	ax,1
	rol	ax,1
	xlat	BYTE PTR ss:[bx]
	stosb
	sub	al,al
	rol	ax,1
	rol	ax,1
	xlat	BYTE PTR ss:[bx]
	stosb
	sub	al,al
	rol	ax,1
	rol	ax,1
	xlat	BYTE PTR ss:[bx]
	stosb
	sub	al,al
	rol	ax,1
	rol	ax,1
	xlat	BYTE PTR ss:[bx]
	stosb
	add	di,WORD PTR ss:_text_stride
	loop	next_row
	sub	di,WORD PTR ss:_text_back
	jmp	next_char
text_end:
	mov	ax,DGROUP
	mov	ds,ax
	pop	di
	pop	si
	pop	bp
	ret
_draw_text	ENDP

; Unused: a far entry to clear_slots.
	PUBLIC	_far_clear_slots
_far_clear_slots	PROC NEAR
	call	_clear_slots
	retf
_far_clear_slots	ENDP

; int mouse_init(int no_mouse): use the mouse driver if wanted and present,
; limiting it to 320x200; poll_mouse then reads it.  Returns 1 if in use.
	PUBLIC	_mouse_init
_mouse_init	PROC NEAR
	mov	bx,sp
	cmp	BYTE PTR [bx+2],0
	jne	no_mouse
	mov	bx,33h*4		; is int 33h set at all?
	sub	ax,ax
	mov	es,ax
	mov	cx,WORD PTR es:[bx]
	or	cx,WORD PTR es:[bx+2]
	je	no_mouse
	int	33h			; ax = 0: reset
	or	ax,ax
	je	no_mouse
	mov	WORD PTR _mouse_poll_fn,OFFSET _mouse_read
	mov	ax,7
	mov	cx,0
	mov	dx,319
	int	33h
	mov	ax,8
	mov	cx,0
	mov	dx,199
	int	33h
	mov	cx,ds
	mov	es,cx
	mov	ax,1
	ret
no_mouse:
	mov	WORD PTR _mouse_poll_fn,OFFSET _mouse_none
	mov	cx,ds
	mov	es,cx
	ret
_mouse_init	ENDP

; poll_mouse(): set mouse_buttons, mouse_x and mouse_y.
	PUBLIC	_poll_mouse
_poll_mouse	PROC NEAR
	mov	ax,WORD PTR _mouse_poll_fn
	jmp	ax
_poll_mouse	ENDP

	PUBLIC	_mouse_read
_mouse_read	PROC NEAR
	push	bp
	mov	ax,3
	int	33h
	mov	WORD PTR _mouse_buttons,bx
	mov	WORD PTR _mouse_x,cx
	mov	WORD PTR _mouse_y,dx
	pop	bp
	ret
_mouse_read	ENDP

	PUBLIC	_mouse_none
_mouse_none	PROC NEAR
	sub	ax,ax
	mov	WORD PTR _mouse_buttons,ax
	mov	WORD PTR _mouse_x,ax
	mov	WORD PTR _mouse_y,ax
	ret
_mouse_none	ENDP

; long bios_ticks(): the BIOS tick count.
	PUBLIC	_bios_ticks
_bios_ticks	PROC NEAR
	sub	ax,ax
	int	1Ah
	mov	ax,dx
	mov	dx,cx
	ret
_bios_ticks	ENDP

; int key_waiting()
	PUBLIC	_key_waiting
_key_waiting	PROC NEAR
	mov	ah,1
	int	16h
	mov	ax,0
	je	no_key
	inc	ax
no_key:
	ret
_key_waiting	ENDP

; Ignore Ctrl-Break: int 1Bh does nothing and DOS break checking is off.
	PUBLIC	_hook_int1b
_hook_int1b	PROC NEAR
	mov	ax,351Bh
	int	21h
	mov	WORD PTR _old_int1b,bx
	mov	WORD PTR _old_int1b+2,es
	mov	ax,251Bh
	mov	dx,cs
	mov	ds,dx
	mov	dx,OFFSET _int1b_handler
	int	21h
	mov	dx,ss
	mov	ds,dx
	mov	ax,3301h
	mov	dl,0
	int	21h
	ret
_hook_int1b	ENDP

	PUBLIC	_int1b_handler
_int1b_handler	PROC NEAR
	iret
_int1b_handler	ENDP

	PUBLIC	_restore_int1b
_restore_int1b	PROC NEAR
	mov	ax,251Bh
	lds	dx,DWORD PTR _old_int1b
	int	21h
	mov	ax,ss
	mov	ds,ax
	ret
_restore_int1b	ENDP

; set_video_mode(int mode)
	PUBLIC	_set_video_mode
_set_video_mode	PROC NEAR
	push	bp
	mov	bp,sp
	push	si
	push	di
	mov	al,BYTE PTR [bp+4]
	mov	ah,0
	int	10h
	pop	di
	pop	si
	pop	bp
	ret
_set_video_mode	ENDP

int24_ds	dw	0		; DGROUP, for the handler

; Critical errors: a disk that is not ready (error code 0 in di) counts in
; res_error and is ignored; anything else fails the call.
	PUBLIC	_int24_handler
_int24_handler	PROC NEAR
	test	di,0FFh
	jne	int24_fail
	push	ds
	mov	ds,WORD PTR cs:int24_ds
	dec	WORD PTR _res_error
	pop	ds
	sub	al,al			; ignore
	iret
int24_fail:
	mov	al,1			; retry
	iret
_int24_handler	ENDP

	PUBLIC	_hook_int24
_hook_int24	PROC NEAR
	push	bp
	mov	bp,sp
	push	si
	push	di
	mov	ax,3524h
	int	21h
	mov	WORD PTR _old_int24,bx
	mov	WORD PTR _old_int24+2,es
	mov	ax,cs
	mov	ds,ax
	mov	dx,OFFSET _int24_handler
	mov	ax,2524h
	int	21h
	mov	ax,cs
	mov	ds,ax
	mov	ax,ss
	mov	WORD PTR cs:int24_ds,ax
	mov	ds,ax
	pop	di
	pop	si
	pop	bp
	ret
_hook_int24	ENDP

	PUBLIC	_unhook_int24
_unhook_int24	PROC NEAR
	push	bp
	push	si
	push	di
	mov	ax,2524h
	mov	dx,WORD PTR _old_int24
	mov	ds,WORD PTR _old_int24+2
	int	21h
	mov	ax,ss
	mov	ds,ax
	pop	di
	pop	si
	pop	bp
	ret
_unhook_int24	ENDP

; set_cursor(int row, int col): text-mode cursor, page 0.
	PUBLIC	_set_cursor
_set_cursor	PROC NEAR
	push	bp
	mov	bp,sp
	push	si
	push	di
	mov	dh,BYTE PTR [bp+4]
	mov	dl,BYTE PTR [bp+6]
	mov	ah,2
	sub	bx,bx
	int	10h
	pop	di
	pop	si
	pop	bp
	ret
_set_cursor	ENDP

_TEXT	ENDS
END
