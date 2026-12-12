; The blitter: copies a rectangle of 4-bit pixels between buffers, as set
; up in a parameter block (src_ofs ... rows_left), and scroll_up, which
; uses it to scroll part of a sprite up: CS:D4F2-D845.
; Hand-written assembly (MASM 5.0).  Names are provisional.
;
; Buffers are sprites: a far pointer to an 8-byte header (word 2 is the
; width in bytes), pixels after it, two to a byte.  blit_x odd means the
; source is shifted by a pixel (a nibble).  blit_mode picks:
;	0  draw through mask_tbl (colour 0 transparent) with the colours
;	   translated through two tables alternating each row (dithering)
;	1  copy with translated colours
;	2  plain copy, then fill fill_rows rows with colour 15
; mask_left and mask_right trim the first and last word of each row.

	TITLE	blit.asm
	NAME	BLIT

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
EXTRN	_blit_dst:DWORD
EXTRN	_blit_jumps:WORD
EXTRN	_blit_mode:WORD
EXTRN	_blit_rows:WORD
EXTRN	_blit_src:DWORD
EXTRN	_blit_words:WORD
EXTRN	_blit_x:WORD
EXTRN	_colour_phase:BYTE
EXTRN	_colour_step:WORD
EXTRN	_colour_tbl:WORD
EXTRN	_dst_ofs:WORD
EXTRN	_dst_skip:WORD
EXTRN	_fill_rows:WORD
EXTRN	_mask_left:WORD
EXTRN	_mask_right:WORD
EXTRN	_mask_tbl:BYTE
EXTRN	_rows_left:WORD
EXTRN	_src_ofs:WORD
EXTRN	_src_skip:WORD
_TEXT	SEGMENT

; blit(): ds, es, si, di and bp are all used, so data is reached through ss.
	PUBLIC	_blit
_blit	PROC NEAR
	push	ds
	push	si
	push	di
	push	bp
	mov	ax,WORD PTR _blit_words
	or	ax,ax
	jne	have_width
	jmp	blit_end
have_width:
	mov	ax,WORD PTR _blit_rows
	or	ax,ax
	jne	have_rows
	jmp	blit_end
have_rows:
	mov	ax,WORD PTR _colour_tbl
	mov	bx,100h
	test	BYTE PTR _colour_phase,1
	je	phase_set
	add	ax,bx
	neg	bx
phase_set:
	mov	WORD PTR _colour_tbl,ax
	mov	WORD PTR _colour_step,bx
	les	di,DWORD PTR _blit_dst
	mov	ax,di
	mov	cl,4
	shr	ax,cl
	mov	bx,es
	add	ax,bx
	dec	ax
	mov	es,ax
	and	di,0Fh
	add	di,10h
	lds	si,DWORD PTR _blit_src
	mov	ax,si
	mov	cl,4
	shr	ax,cl
	mov	bx,ds
	add	ax,bx
	mov	ds,ax
	and	si,0Fh
	mov	ax,WORD PTR ss:_blit_x
	mov	bx,ax
	sar	ax,1
	add	ax,WORD PTR ss:_dst_ofs
	add	di,ax
	add	si,WORD PTR ss:_src_ofs
	and	bx,1
	mov	ax,WORD PTR ss:_blit_mode
	shl	ax,1
	add	bx,ax
	shl	bx,1
	jmp	WORD PTR ss:_blit_jumps[bx]
; mode 0, even x
	PUBLIC	_blit_mask
_blit_mask	LABEL	NEAR
	mov	bx,OFFSET DGROUP:_mask_tbl
	mov	ax,WORD PTR ss:_blit_rows
	mov	WORD PTR ss:_rows_left,ax
	mov	dx,WORD PTR ss:_colour_tbl
mask_row:
	mov	cx,WORD PTR ss:_blit_words
	lodsw
	and	ax,WORD PTR ss:_mask_left
	dec	cx
	je	mask_last
mask_word:
	mov	bp,ax
	xlat	BYTE PTR ss:[bx]
	xchg	al,ah
	xlat	BYTE PTR ss:[bx]
	xchg	al,ah
	and	ax,WORD PTR es:[di]
	xchg	bp,ax
	xchg	dx,bx
	xlat	BYTE PTR ss:[bx]
	xchg	al,ah
	xlat	BYTE PTR ss:[bx]
	xchg	al,ah
	xchg	dx,bx
	or	ax,bp
	stosw
	lodsw
	loop	mask_word
mask_last:
	and	ax,WORD PTR ss:_mask_right
	mov	bp,ax
	xlat	BYTE PTR ss:[bx]
	xchg	al,ah
	xlat	BYTE PTR ss:[bx]
	xchg	al,ah
	and	ax,WORD PTR es:[di]
	xchg	bp,ax
	xchg	dx,bx
	xlat	BYTE PTR ss:[bx]
	xchg	al,ah
	xlat	BYTE PTR ss:[bx]
	xchg	al,ah
	xchg	dx,bx
	or	ax,bp
	stosw
	add	si,WORD PTR ss:_src_skip
	add	di,WORD PTR ss:_dst_skip
	add	dx,WORD PTR ss:_colour_step
	neg	WORD PTR ss:_colour_step
	dec	WORD PTR ss:_rows_left
	jne	mask_row
	jmp	blit_end
; mode 0, odd x: each word is shifted right a nibble, carrying in dh
	PUBLIC	_blit_mask_odd
_blit_mask_odd	LABEL	NEAR
	mov	bx,OFFSET DGROUP:_mask_tbl
	mov	cx,WORD PTR ss:_blit_words
	xor	dx,dx
	lodsw
	and	ax,WORD PTR ss:_mask_left
	dec	cx
	je	mask_odd_last
mask_odd_word:
	ror	ax,1
	ror	ax,1
	ror	ax,1
	ror	ax,1
	mov	dl,al
	and	al,0Fh
	or	al,dh
	mov	dh,dl
	and	dh,0F0h
	mov	bp,ax
	xlat	BYTE PTR ss:[bx]
	xchg	al,ah
	xlat	BYTE PTR ss:[bx]
	xchg	al,ah
	and	ax,WORD PTR es:[di]
	xchg	bp,ax
	mov	bx,WORD PTR ss:_colour_tbl
	xlat	BYTE PTR ss:[bx]
	xchg	al,ah
	xlat	BYTE PTR ss:[bx]
	xchg	al,ah
	mov	bx,OFFSET DGROUP:_mask_tbl
	or	ax,bp
	stosw
	lodsw
	loop	mask_odd_word
mask_odd_last:
	and	ax,WORD PTR ss:_mask_right
	ror	ax,1
	ror	ax,1
	ror	ax,1
	ror	ax,1
	mov	dl,al
	and	al,0Fh
	or	al,dh
	mov	dh,dl
	and	dh,0F0h
	mov	bp,ax
	xlat	BYTE PTR ss:[bx]
	xchg	al,ah
	xlat	BYTE PTR ss:[bx]
	xchg	al,ah
	and	ax,WORD PTR es:[di]
	xchg	bp,ax
	mov	bx,WORD PTR ss:_colour_tbl
	xlat	BYTE PTR ss:[bx]
	xchg	al,ah
	xlat	BYTE PTR ss:[bx]
	xchg	al,ah
	or	ax,bp
	stosw
	mov	al,dh
	xlat	BYTE PTR ss:[bx]
	xchg	al,dh
	add	bx,WORD PTR ss:_colour_step
	neg	WORD PTR ss:_colour_step
	mov	WORD PTR ss:_colour_tbl,bx
	mov	bx,OFFSET DGROUP:_mask_tbl
	xlat	BYTE PTR ss:[bx]
	and	al,BYTE PTR es:[di]
	or	al,dh
	mov	BYTE PTR es:[di],al
	add	si,WORD PTR ss:_src_skip
	add	di,WORD PTR ss:_dst_skip
	dec	WORD PTR ss:_blit_rows
	je	mask_odd_end
	jmp	_blit_mask_odd
mask_odd_end:
	jmp	blit_end
; mode 1, even x
	PUBLIC	_blit_xlat
_blit_xlat	LABEL	NEAR
	mov	bx,WORD PTR ss:_colour_tbl
	mov	bp,WORD PTR ss:_mask_right
	mov	dx,WORD PTR ss:_blit_rows
xlat_row:
	mov	cx,WORD PTR ss:_blit_words
	lodsw
	and	ax,WORD PTR ss:_mask_left
	xlat	BYTE PTR ss:[bx]
	xchg	al,ah
	xlat	BYTE PTR ss:[bx]
	xchg	al,ah
	dec	cx
	je	xlat_last
xlat_word:
	stosw
	lodsw
	xlat	BYTE PTR ss:[bx]
	xchg	al,ah
	xlat	BYTE PTR ss:[bx]
	xchg	al,ah
	loop	xlat_word
xlat_last:
	and	ax,bp
	stosw
	add	si,WORD PTR ss:_src_skip
	add	di,WORD PTR ss:_dst_skip
	add	bx,WORD PTR ss:_colour_step
	neg	WORD PTR ss:_colour_step
	dec	dx
	jne	xlat_row
	jmp	blit_end
; mode 1, odd x
	PUBLIC	_blit_xlat_odd
_blit_xlat_odd	LABEL	NEAR
	mov	bx,WORD PTR ss:_colour_tbl
xlat_odd_row:
	mov	cx,WORD PTR ss:_blit_words
	xor	dx,dx
	lodsw
	and	ax,WORD PTR ss:_mask_left
	dec	cx
	je	xlat_odd_last
xlat_odd_word:
	ror	ax,1
	ror	ax,1
	ror	ax,1
	ror	ax,1
	mov	dl,al
	and	al,0Fh
	or	al,dh
	mov	dh,dl
	and	dh,0F0h
	xlat	BYTE PTR ss:[bx]
	xchg	al,ah
	xlat	BYTE PTR ss:[bx]
	xchg	al,ah
	stosw
	lodsw
	loop	xlat_odd_word
xlat_odd_last:
	and	ax,WORD PTR ss:_mask_right
	ror	ax,1
	ror	ax,1
	ror	ax,1
	ror	ax,1
	mov	dl,al
	and	al,0Fh
	or	al,dh
	mov	dh,dl
	and	dh,0F0h
	xlat	BYTE PTR ss:[bx]
	xchg	al,ah
	xlat	BYTE PTR ss:[bx]
	xchg	al,ah
	stosw
	and	BYTE PTR es:[di],0Fh
	mov	al,dh
	xlat	BYTE PTR ss:[bx]
	or	BYTE PTR es:[di],al
	add	si,WORD PTR ss:_src_skip
	add	di,WORD PTR ss:_dst_skip
	add	bx,WORD PTR ss:_colour_step
	neg	WORD PTR ss:_colour_step
	dec	WORD PTR ss:_blit_rows
	jne	xlat_odd_row
	jmp	blit_end
; mode 2 (either x)
	PUBLIC	_blit_copy
_blit_copy	LABEL	NEAR
	mov	bx,WORD PTR ss:_mask_left
	mov	bp,WORD PTR ss:_mask_right
	mov	dx,WORD PTR ss:_blit_rows
copy_row:
	mov	cx,WORD PTR ss:_blit_words
	lodsw
	and	ax,bx
	dec	cx
	je	copy_last
copy_word:
	stosw
	lodsw
	loop	copy_word
copy_last:
	and	ax,bp
	stosw
	add	si,WORD PTR ss:_src_skip
	add	di,WORD PTR ss:_dst_skip
	dec	dx
	jne	copy_row
	mov	ax,0FFFFh
	mov	dx,WORD PTR ss:_fill_rows
fill_row:
	mov	cx,WORD PTR ss:_blit_words
	rep	stosw
	add	di,WORD PTR ss:_dst_skip
	dec	dx
	jne	fill_row
	jmp	blit_end
blit_end:
	pop	bp
	pop	di
	pop	si
	pop	ds
	ret
_blit	ENDP

; scroll_up(struct sprite far *s, int x0, int y0, int x1, int y1, int n):
; move the rectangle x0..x1, y0..y1 up n rows, clearing the n rows at
; the bottom.
	PUBLIC	_scroll_up
_scroll_up	PROC NEAR
	push	bp
	mov	bp,sp
	push	si
	push	di
	les	di,DWORD PTR [bp+4]
	mov	ax,di
	add	ax,8
	mov	WORD PTR _blit_src,ax
	mov	WORD PTR _blit_dst,ax
	mov	ax,es
	mov	WORD PTR _blit_src+2,ax
	mov	WORD PTR _blit_dst+2,ax
	mov	ax,WORD PTR [bp+0Ah]
	mul	WORD PTR es:[di+4]
	mov	bx,WORD PTR [bp+8]
	shr	bx,1
	add	ax,bx
	mov	WORD PTR _dst_ofs,ax
	mov	bx,ax
	mov	ax,WORD PTR [bp+10h]
	mov	WORD PTR _fill_rows,ax
	mul	WORD PTR es:[di+4]
	add	bx,ax
	mov	WORD PTR _src_ofs,bx
	mov	ax,WORD PTR [bp+0Ch]
	sub	ax,WORD PTR [bp+8]
	inc	ax
	shr	ax,1
	shr	ax,1
	mov	WORD PTR _blit_words,ax
	shl	ax,1
	sub	ax,WORD PTR es:[di+4]
	neg	ax
	mov	WORD PTR _src_skip,ax
	mov	WORD PTR _dst_skip,ax
	mov	ax,WORD PTR [bp+0Eh]
	sub	ax,WORD PTR [bp+0Ah]
	inc	ax
	sub	ax,WORD PTR _fill_rows
	mov	WORD PTR _blit_rows,ax
	mov	ax,0FFFFh
	mov	WORD PTR _mask_left,ax
	mov	WORD PTR _mask_right,ax
	inc	ax
	mov	WORD PTR _blit_x,ax
	inc	ax
	inc	ax
	mov	WORD PTR _blit_mode,ax
	call	_blit
	pop	di
	pop	si
	pop	bp
	ret
_scroll_up	ENDP

_TEXT	ENDS
END
