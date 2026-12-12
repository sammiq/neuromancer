; Sprite layers: up to 11 sprites drawn over the room picture, kept in
; layers[], and redrawing the parts of the screen they change through the
; blitter: CS:CF48-D4F0.
; Hand-written assembly (MASM 5.0).  Names are provisional.
;
; A layer (22h bytes):
;	+00h	flags: bit 0 in use, bits 4-5 blitter mode
;	+01h	0 drawn, 1 moved or changed, 2 being removed
;	+02h	x, y
;	+06h	dx, dy to apply at the next flush
;	+0Ah	the sprite's 8-byte header, then +12h far pointer to its pixels
;	+16h	the same as last drawn (header, +1Eh pixels)
; Rectangles (dirty_*, lrect_*) are x0, y0, x1, y1, w, h; x in pixels, kept
; to whole words of 4 pixels.

	TITLE	layers.asm
	NAME	LAYERS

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
EXTRN	_blit:NEAR
EXTRN	_blit_dst:DWORD
EXTRN	_blit_mode:WORD
EXTRN	_blit_rows:WORD
EXTRN	_blit_src:DWORD
EXTRN	_blit_words:WORD
EXTRN	_blit_x:WORD
EXTRN	_colour_phase:BYTE
EXTRN	_colour_tbl:WORD
EXTRN	_cur_layer:WORD
EXTRN	_dirty_h:WORD
EXTRN	_dirty_w:WORD
EXTRN	_dirty_x0:WORD
EXTRN	_dirty_x1:WORD
EXTRN	_dirty_y0:WORD
EXTRN	_dirty_y1:WORD
EXTRN	_dst_ofs:WORD
EXTRN	_dst_skip:WORD
EXTRN	_frame_buf:BYTE
EXTRN	_layers:BYTE
EXTRN	_layers_end:WORD
EXTRN	_lmask_tbl:WORD
EXTRN	_lrect_h:WORD
EXTRN	_lrect_w:WORD
EXTRN	_lrect_x0:WORD
EXTRN	_lrect_x1:WORD
EXTRN	_lrect_y0:WORD
EXTRN	_lrect_y1:WORD
EXTRN	_mask_left:WORD
EXTRN	_mask_right:WORD
EXTRN	_rmask_tbl:WORD
EXTRN	_src_ofs:WORD
EXTRN	_src_skip:WORD
EXTRN	_text_font:DWORD	; video driver: copy to the screen
EXTRN	_xlat_tbl:BYTE		; 2 colour tables of 256 per layer
_TEXT	SEGMENT

; layers_init(): clear all layers.
	PUBLIC	_layers_init
_layers_init	PROC NEAR
	push	si
	push	di
	mov	ax,ds
	mov	es,ax
	mov	cx,0BBh
	sub	ax,ax
	mov	di,OFFSET DGROUP:_layers
	rep	stosw
	pop	di
	pop	si
	ret
_layers_init	ENDP

; place_sprite(int n, int x, int y, struct sprite far *s, int mode):
; put sprite s in layer n, replacing what was there.
	PUBLIC	_place_sprite
_place_sprite	PROC NEAR
	push	bp
	mov	bp,sp
	push	si
	push	di
	mov	ax,WORD PTR [bp+4]
	mov	bl,22h
	mul	bl
	mov	bx,ax
	add	bx,OFFSET DGROUP:_layers
	cmp	BYTE PTR [bx],0
	je	place_clear
	push	bx
	push	WORD PTR [bp+4]
	call	_free_layer
	call	_flush_cursor
	add	sp,2
	pop	bx
place_clear:
	mov	di,bx
	mov	ax,ds
	mov	es,ax
	sub	ax,ax
	mov	cx,22h
	rep	stosb
	mov	ax,WORD PTR [bp+6]
	mov	WORD PTR [bx+2],ax
	mov	ax,WORD PTR [bp+8]
	mov	WORD PTR [bx+4],ax
	les	di,DWORD PTR [bp+0Ah]
	add	di,8
	mov	WORD PTR [bx+12h],di
	mov	WORD PTR [bx+14h],es
	mov	WORD PTR [bx+1Eh],di
	mov	WORD PTR [bx+20h],es
	sub	di,8
	mov	cx,4
	lea	si,WORD PTR [bx+0Ah]
place_hdr:
	mov	ax,WORD PTR es:[di]
	mov	WORD PTR [si],ax
	mov	WORD PTR [si+0Ch],ax
	add	si,2
	add	di,2
	loop	place_hdr
	mov	al,BYTE PTR [bp+0Eh]
	mov	cl,4
	shl	al,cl
	and	al,10h
	or	al,1
	mov	BYTE PTR [bx],al
	mov	BYTE PTR [bx+1],1
	pop	di
	pop	si
	pop	bp
	ret
_place_sprite	ENDP

; draw_sprite(int n, int dx, int dy, struct sprite far *s): move layer n
; by dx, dy and change its sprite (if s is not null).
	PUBLIC	_draw_sprite
_draw_sprite	PROC NEAR
	push	bp
	mov	bp,sp
	push	si
	push	di
	mov	ax,WORD PTR [bp+4]
	mov	bl,22h
	mul	bl
	mov	bx,ax
	add	bx,OFFSET DGROUP:_layers
	mov	BYTE PTR [bx+1],1
	mov	ax,WORD PTR [bp+6]
	mov	WORD PTR [bx+6],ax
	mov	ax,WORD PTR [bp+8]
	mov	WORD PTR [bx+8],ax
	les	di,DWORD PTR [bp+0Ah]
	mov	ax,es
	or	ax,ax
	jne	draw_new
	or	di,di
	jne	draw_new
	jmp	SHORT draw_done
draw_new:
	add	di,8
	mov	WORD PTR [bx+12h],di
	mov	WORD PTR [bx+14h],es
	sub	di,8
	mov	cx,4
	lea	si,WORD PTR [bx+0Ah]
draw_hdr:
	mov	ax,WORD PTR es:[di]
	mov	WORD PTR [si],ax
	add	si,2
	add	di,2
	loop	draw_hdr
draw_done:
	pop	di
	pop	si
	pop	bp
	ret
_draw_sprite	ENDP

; draw_cursor(int n, int x, int y, struct sprite far *s): the same with
; an absolute position.
	PUBLIC	_draw_cursor
_draw_cursor	PROC NEAR
	push	bp
	mov	bp,sp
	push	si
	push	di
	mov	ax,WORD PTR [bp+4]
	mov	bl,22h
	mul	bl
	mov	bx,ax
	add	bx,OFFSET DGROUP:_layers
	mov	BYTE PTR [bx+1],1
	mov	ax,WORD PTR [bp+6]
	sub	ax,WORD PTR [bx+2]
	mov	WORD PTR [bx+6],ax
	mov	ax,WORD PTR [bp+8]
	sub	ax,WORD PTR [bx+4]
	mov	WORD PTR [bx+8],ax
	les	di,DWORD PTR [bp+0Ah]
	mov	ax,es
	or	ax,ax
	jne	cur_new
	or	di,di
	jne	cur_new
	jmp	SHORT cur_done
cur_new:
	add	di,8
	mov	WORD PTR [bx+12h],di
	mov	WORD PTR [bx+14h],es
	sub	di,8
	mov	cx,4
	lea	si,WORD PTR [bx+0Ah]
cur_hdr:
	mov	ax,WORD PTR es:[di]
	mov	WORD PTR [si],ax
	add	si,2
	add	di,2
	loop	cur_hdr
cur_done:
	pop	di
	pop	si
	pop	bp
	ret
_draw_cursor	ENDP

; free_layer(int n): remove layer n at the next flush.
	PUBLIC	_free_layer
_free_layer	PROC NEAR
	push	bp
	mov	bp,sp
	mov	ax,WORD PTR [bp+4]
	mov	bl,22h
	mul	bl
	mov	bx,ax
	add	bx,OFFSET DGROUP:_layers
	mov	BYTE PTR [bx+1],2
	pop	bp
	ret
_free_layer	ENDP

; show_layer(int n): drop layer n at once, without redrawing.
	PUBLIC	_show_layer
_show_layer	PROC NEAR
	push	bp
	mov	bp,sp
	mov	ax,WORD PTR [bp+4]
	mov	bl,22h
	mul	bl
	mov	bx,ax
	add	bx,OFFSET DGROUP:_layers
	mov	BYTE PTR [bx],0
	pop	bp
	ret
_show_layer	ENDP

; flush_cursor(): redraw what changed, top layer first, and apply the
; pending moves.
	PUBLIC	_flush_cursor
_flush_cursor	PROC NEAR
	push	bp
	mov	bp,sp
	push	si
	push	di
	mov	bx,OFFSET DGROUP:_layers+10*22h
	mov	WORD PTR _cur_layer,bx
flush_next:
	cmp	BYTE PTR [bx],0
	je	flush_skip
	cmp	BYTE PTR [bx+1],0
	je	flush_skip
	push	bx
	call	_layer_dirty
	add	sp,2
	sub	cx,cx
	mov	bx,WORD PTR _cur_layer
	mov	ax,WORD PTR [bx+6]
	mov	WORD PTR [bx+6],cx
	add	WORD PTR [bx+2],ax
	mov	ax,WORD PTR [bx+8]
	mov	WORD PTR [bx+8],cx
	add	WORD PTR [bx+4],ax
	mov	ax,ds
	mov	es,ax
	lea	si,WORD PTR [bx+0Ah]
	lea	di,WORD PTR [bx+16h]
	mov	cx,6
	rep	movsw
	push	WORD PTR _dirty_h
	push	WORD PTR _dirty_y0
	call	_redraw_rows
	add	sp,4
flush_skip:
	mov	bx,WORD PTR _cur_layer
	mov	BYTE PTR [bx+1],0
	sub	bx,22h
	mov	WORD PTR _cur_layer,bx
	cmp	bx,OFFSET DGROUP:_layers-22h
	jne	flush_next
	pop	di
	pop	si
	pop	bp
	ret
_flush_cursor	ENDP

; show_rect_pic(int x0, int y0, int x1, int y1): redraw a rectangle.
	PUBLIC	_show_rect_pic
_show_rect_pic	PROC NEAR
	push	bp
	mov	bp,sp
	push	si
	push	di
	lea	si,WORD PTR [bp+4]
	mov	ax,ds
	mov	es,ax
	mov	di,OFFSET DGROUP:_dirty_x0
	lodsw
	and	al,0FCh
	stosw
	movsw
	lodsw
	or	al,3
	stosw
	movsw
	sub	ax,WORD PTR _dirty_x0
	inc	ax
	mov	WORD PTR _dirty_w,ax
	mov	ax,WORD PTR _dirty_y1
	mov	bx,WORD PTR _dirty_y0
	sub	ax,bx
	inc	ax
	mov	WORD PTR _dirty_h,ax
	push	ax
	push	bx
	call	_redraw_rows
	add	sp,4
	pop	di
	pop	si
	pop	bp
	ret
_show_rect_pic	ENDP

; show_rect(int n, int x0, int y0, int x1, int y1): redraw a rectangle
; with layers 0..n only.
	PUBLIC	_show_rect
_show_rect	PROC NEAR
	push	bp
	mov	bp,sp
	push	si
	push	di
	std
	lea	si,WORD PTR [bp+0Ch]
	mov	cx,4
push_args:
	lodsw
	push	ax
	loop	push_args
	cld
	mov	bx,WORD PTR [bp+4]
	mov	ax,22h
	mul	bx
	add	ax,OFFSET DGROUP:_layers+22h
	mov	WORD PTR _layers_end,ax
	call	_show_rect_pic
	add	sp,8
	mov	WORD PTR _layers_end,OFFSET DGROUP:_layers_end
	pop	di
	pop	si
	pop	bp
	ret
_show_rect	ENDP

; layer_pos(int n, int *x, int *y)  (It never turns n into the layer's
; address, so it really returns the words at DS:n+2 and DS:n+4.)
	PUBLIC	_layer_pos
_layer_pos	PROC NEAR
	push	bp
	mov	bp,sp
	push	si
	mov	bx,WORD PTR [bp+4]
	mov	ax,22h
	mul	bx
	mov	si,WORD PTR [bp+6]
	mov	ax,WORD PTR [bx+2]
	mov	WORD PTR [si],ax
	mov	si,WORD PTR [bp+8]
	mov	ax,WORD PTR [bx+4]
	mov	WORD PTR [si],ax
	pop	si
	pop	bp
	ret
_layer_pos	ENDP

; layer_dirty(struct layer *l): dirty = old and new rectangles of l, on
; the screen.
	PUBLIC	_layer_dirty
_layer_dirty	PROC NEAR
	push	bp
	mov	bp,sp
	mov	bx,WORD PTR [bp+4]
	lea	ax,WORD PTR [bx+16h]
	push	ax
	mov	ax,OFFSET DGROUP:_dirty_x0
	push	ax
	push	bx
	call	_layer_rect
	add	sp,6
	mov	bx,WORD PTR [bp+4]
	lea	ax,WORD PTR [bx+0Ah]
	push	ax
	mov	ax,OFFSET DGROUP:_lrect_x0
	push	ax
	push	bx
	call	_layer_rect
	add	sp,6
	mov	bx,WORD PTR [bp+4]
	mov	cx,WORD PTR [bx+6]
	mov	dx,WORD PTR [bx+8]
	add	WORD PTR _lrect_x0,cx
	add	WORD PTR _lrect_y0,dx
	add	WORD PTR _lrect_x1,cx
	add	WORD PTR _lrect_y1,dx
	mov	ax,WORD PTR _lrect_x0
	cmp	ax,WORD PTR _dirty_x0
	jle	x0_lo
	mov	ax,WORD PTR _dirty_x0
x0_lo:
	sub	bx,bx
	cmp	ax,bx
	jge	x0_set
	mov	ax,bx
x0_set:
	and	al,0FCh
	mov	WORD PTR _dirty_x0,ax
	mov	ax,WORD PTR _lrect_y0
	cmp	ax,WORD PTR _dirty_y0
	jle	y0_lo
	mov	ax,WORD PTR _dirty_y0
y0_lo:
	cmp	ax,bx
	jge	y0_set
	mov	ax,bx
y0_set:
	mov	WORD PTR _dirty_y0,ax
	mov	ax,WORD PTR _lrect_x1
	cmp	ax,WORD PTR _dirty_x1
	jge	x1_hi
	mov	ax,WORD PTR _dirty_x1
x1_hi:
	cmp	ax,13Fh
	jle	x1_set
	mov	ax,13Fh
x1_set:
	or	al,3
	mov	WORD PTR _dirty_x1,ax
	mov	ax,WORD PTR _lrect_y1
	cmp	ax,WORD PTR _dirty_y1
	jge	y1_hi
	mov	ax,WORD PTR _dirty_y1
y1_hi:
	cmp	ax,0C7h
	jle	y1_set
	mov	ax,0C7h
y1_set:
	mov	WORD PTR _dirty_y1,ax
	mov	ax,WORD PTR _dirty_x1
	sub	ax,WORD PTR _dirty_x0
	inc	ax
	mov	WORD PTR _dirty_w,ax
	mov	ax,WORD PTR _dirty_y1
	sub	ax,WORD PTR _dirty_y0
	inc	ax
	mov	WORD PTR _dirty_h,ax
	pop	bp
	ret
_layer_dirty	ENDP

; layer_rect(struct layer *l, int *rect, int *hdr): rectangle of l with
; the sprite header hdr.
	PUBLIC	_layer_rect
_layer_rect	PROC NEAR
	push	bp
	mov	bp,sp
	mov	ax,ds
	mov	es,ax
	mov	bx,WORD PTR [bp+4]
	mov	di,WORD PTR [bp+6]
	mov	si,WORD PTR [bp+8]
	mov	ax,WORD PTR [bx+2]
	sub	ax,WORD PTR [si]
	stosw
	mov	cx,ax
	mov	ax,WORD PTR [bx+4]
	sub	ax,WORD PTR [si+2]
	stosw
	mov	dx,ax
	mov	ax,WORD PTR [si+4]
	shl	ax,1
	add	ax,cx
	dec	ax
	stosw
	mov	cx,ax
	mov	ax,WORD PTR [si+6]
	add	ax,dx
	dec	ax
	stosw
	mov	dx,ax
	inc	cx
	mov	ax,cx
	stosw
	inc	dx
	mov	ax,cx
	stosw
	pop	bp
	ret
_layer_rect	ENDP

; redraw_rows(int y, int h): draw every layer into frame_buf for the
; dirty columns of rows y..y+h-1, then copy them to the screen.  Halves
; the rows while the area would not fit in frame_buf.
	PUBLIC	_redraw_rows
_redraw_rows	PROC NEAR
	push	bp
	mov	bp,sp
	sub	sp,8
	mov	ax,WORD PTR _dirty_w
	shr	ax,1
	mul	WORD PTR [bp+6]
	cmp	ax,5DC0h
	jl	small_enough
	mov	ax,WORD PTR [bp+6]
	shr	ax,1
	push	ax
	push	WORD PTR [bp+4]
	call	_redraw_rows
	add	sp,4
	mov	ax,WORD PTR [bp+6]
	mov	cx,ax
	shr	cx,1
	sub	ax,cx
	push	ax
	add	cx,WORD PTR [bp+4]
	push	cx
	call	_redraw_rows
	add	sp,4
	jmp	redraw_end
small_enough:
	mov	bx,WORD PTR _layers_end
	mov	WORD PTR [bp-8],OFFSET DGROUP:_xlat_tbl+11*200h
next_layer:
	sub	bx,22h
	mov	WORD PTR [bp-2],bx
	sub	WORD PTR [bp-8],200h
	cmp	BYTE PTR [bx],0
	jne	layer_used
	jmp	layer_done
layer_used:
	sub	ax,ax
	mov	al,BYTE PTR [bx]
	mov	cl,4
	shr	ax,cl
	mov	WORD PTR _blit_mode,ax
	lea	ax,WORD PTR [bx+16h]
	mov	cx,WORD PTR [bx+1Eh]
	mov	WORD PTR _blit_src,cx
	mov	cx,WORD PTR [bx+20h]
	mov	WORD PTR _blit_src+2,cx
	cmp	bx,WORD PTR _cur_layer
	jne	layer_draw
	cmp	BYTE PTR [bx+1],2
	jne	layer_draw
	mov	BYTE PTR [bx],0
	jmp	layer_done
layer_draw:
	push	ax
	mov	ax,OFFSET DGROUP:_lrect_x0
	push	ax
	push	bx
	call	_layer_rect
	add	sp,6
	mov	ax,WORD PTR _lrect_x0
	mov	WORD PTR [bp-4],ax
	mov	ax,WORD PTR _lrect_y0
	mov	WORD PTR [bp-6],ax
	push	WORD PTR [bp+6]
	push	WORD PTR [bp+4]
	call	_clip_to_rows
	add	sp,4
	or	ax,ax
	je	layer_done
	mov	ax,WORD PTR [bp-8]
	mov	WORD PTR _colour_tbl,ax
	push	WORD PTR [bp-6]
	push	WORD PTR [bp-4]
	push	WORD PTR [bp+4]
	push	WORD PTR [bp-2]
	call	_draw_layer
	add	sp,8
layer_done:
	mov	bx,WORD PTR [bp-2]
	cmp	bx,OFFSET DGROUP:_layers
	je	to_screen
	jmp	next_layer
to_screen:
	mov	ax,SEG _frame_buf
	push	ax
	mov	ax,4
	push	ax
	push	WORD PTR [bp+6]
	mov	ax,WORD PTR _dirty_w
	shr	ax,1
	push	ax
	push	WORD PTR [bp+4]
	mov	ax,WORD PTR _dirty_x0
	shr	ax,1
	push	ax
	call	DWORD PTR _text_font
	add	sp,0Ch
redraw_end:
	mov	sp,bp
	pop	bp
	ret
_redraw_rows	ENDP

; draw_layer(struct layer *l, int y, int x0, int ly): set up and run the
; blitter for the part of l in lrect.
	PUBLIC	_draw_layer
_draw_layer	PROC NEAR
	push	bp
	mov	bp,sp
	push	si
	push	di
	mov	si,WORD PTR [bp+4]
	mov	ax,WORD PTR _lrect_y0
	mov	WORD PTR _colour_phase,ax
	sub	ax,WORD PTR [bp+0Ah]
	mov	bx,WORD PTR [si+1Ah]
	mul	bx
	mov	bx,WORD PTR _lrect_x0
	sub	bx,WORD PTR [bp+8]
	and	bl,0FCh
	shr	bx,1
	add	ax,bx
	mov	WORD PTR _src_ofs,ax
	mov	ax,WORD PTR _lrect_y0
	sub	ax,WORD PTR [bp+6]
	mov	bx,WORD PTR _dirty_w
	shr	bx,1
	mul	bx
	mov	bx,WORD PTR _lrect_x0
	mov	cx,WORD PTR _dirty_x0
	sub	bx,cx
	and	bl,0FCh
	shr	bx,1
	add	ax,bx
	mov	WORD PTR _dst_ofs,ax
	mov	ax,WORD PTR _lrect_x1
	sub	ax,WORD PTR [bp+8]
	mov	bx,WORD PTR _lrect_x0
	sub	bx,WORD PTR [bp+8]
	and	al,0FCh
	and	bl,0FCh
	sub	ax,bx
	shr	ax,1
	shr	ax,1
	inc	ax
	mov	WORD PTR _blit_words,ax
	shl	ax,1
	mov	bx,WORD PTR [si+1Ah]
	sub	bx,ax
	mov	WORD PTR _src_skip,bx
	mov	bx,WORD PTR _dirty_w
	shr	bx,1
	sub	bx,ax
	mov	WORD PTR _dst_skip,bx
	mov	bx,WORD PTR _lrect_x0
	sub	bx,WORD PTR [bp+8]
	and	bx,3
	shl	bx,1
	mov	ax,WORD PTR _lmask_tbl[bx]
	mov	WORD PTR _mask_left,ax
	mov	bx,WORD PTR _lrect_x1
	sub	bx,WORD PTR [bp+8]
	and	bx,3
	shl	bx,1
	mov	ax,WORD PTR _rmask_tbl[bx]
	mov	WORD PTR _mask_right,ax
	mov	ax,WORD PTR _lrect_h
	mov	WORD PTR _blit_rows,ax
	mov	ax,WORD PTR _lrect_x0
	mov	bx,ax
	sub	ax,WORD PTR [bp+8]
	mov	cx,WORD PTR _dirty_x0
	shl	cx,1
	sub	bx,cx
	and	al,3
	and	bl,3
	sub	bl,al
	sub	ax,ax
	mov	al,bl
	cbw
	mov	WORD PTR _blit_x,ax
	mov	WORD PTR _blit_dst,4
	mov	WORD PTR _blit_dst+2,SEG _frame_buf
	call	_blit
	pop	di
	pop	si
	pop	bp
	ret
_draw_layer	ENDP

; int clip_to_rows(int y, int h): clip lrect to the dirty columns and
; rows y..y+h-1; 0 if nothing is left.
	PUBLIC	_clip_to_rows
_clip_to_rows	PROC NEAR
	push	bp
	mov	bp,sp
	mov	ax,WORD PTR _dirty_x0
	cmp	ax,WORD PTR _lrect_x1
	jg	no_overlap
	mov	ax,WORD PTR _dirty_x1
	cmp	ax,WORD PTR _lrect_x0
	jl	no_overlap
	mov	ax,WORD PTR [bp+4]
	cmp	ax,WORD PTR _lrect_y1
	jg	no_overlap
	add	ax,WORD PTR [bp+6]
	dec	ax
	cmp	ax,WORD PTR _lrect_y0
	jl	no_overlap
	mov	ax,WORD PTR _dirty_x0
	cmp	ax,WORD PTR _lrect_x0
	jge	cx0_set
	mov	ax,WORD PTR _lrect_x0
cx0_set:
	mov	WORD PTR _lrect_x0,ax
	mov	ax,WORD PTR _dirty_x1
	cmp	ax,WORD PTR _lrect_x1
	jle	cx1_set
	mov	ax,WORD PTR _lrect_x1
cx1_set:
	mov	WORD PTR _lrect_x1,ax
	mov	ax,WORD PTR [bp+4]
	cmp	ax,WORD PTR _lrect_y0
	jge	cy0_set
	mov	ax,WORD PTR _lrect_y0
cy0_set:
	mov	WORD PTR _lrect_y0,ax
	mov	ax,WORD PTR [bp+4]
	add	ax,WORD PTR [bp+6]
	dec	ax
	cmp	ax,WORD PTR _lrect_y1
	jle	cy1_set
	mov	ax,WORD PTR _lrect_y1
cy1_set:
	mov	WORD PTR _lrect_y1,ax
	sub	ax,WORD PTR _lrect_y0
	inc	ax
	mov	WORD PTR _lrect_h,ax
	mov	ax,WORD PTR _lrect_x1
	sub	ax,WORD PTR _lrect_x0
	inc	ax
	mov	WORD PTR _lrect_w,ax
	mov	ax,1
	or	ax,ax
	jmp	SHORT clip_end
no_overlap:
	sub	ax,ax
clip_end:
	pop	bp
	ret
_clip_to_rows	ENDP

_TEXT	ENDS
END
