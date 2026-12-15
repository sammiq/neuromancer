; The Huffman unpacker for the game's packed resources: SEG_0FF5.
; Hand-written assembly (MASM 5.0), far code.  Names are provisional.
;
; A packed stream starts with the unpacked size (a long) and the code tree,
; written depth first (bit 1: a leaf, followed by its 8-bit byte).  From the
; tree, build_tables makes unp_codes (code, length per byte value) and
; unp_fast (indexed by the next 8 bits: the byte and its length, or for
; longer codes a pointer to a list in unp_long).  Input comes 512 bytes at
; a time into unp_buf through read_chunk (or from memory after src_memory).
; While decoding: dx holds the next bits, ch how many are valid, si points
; into unp_buf, es:di at the output.

	TITLE	unpack.asm
	NAME	UNPACK

UNPACK_TEXT	SEGMENT  BYTE PUBLIC 'CODE'
UNPACK_TEXT	ENDS
_DATA	SEGMENT  WORD PUBLIC 'DATA'
_DATA	ENDS
CONST	SEGMENT  WORD PUBLIC 'CONST'
CONST	ENDS
_BSS	SEGMENT  WORD PUBLIC 'BSS'
_BSS	ENDS
DGROUP	GROUP	CONST, _BSS, _DATA
	ASSUME  CS: UNPACK_TEXT, DS: DGROUP, SS: DGROUP
EXTRN	_read_chunk:FAR
EXTRN	_unp_bits:WORD
EXTRN	_unp_buf:BYTE
EXTRN	_unp_codes:WORD
EXTRN	_unp_count:WORD
EXTRN	_unp_fast:WORD
EXTRN	_unp_from_mem:BYTE
EXTRN	_unp_left:DWORD
EXTRN	_unp_long:WORD
EXTRN	_unp_masks:BYTE
EXTRN	_unp_mem:DWORD
EXTRN	_unp_nbits:WORD
EXTRN	_unp_pos:WORD
EXTRN	_unp_prefix:BYTE
EXTRN	_unp_sum:BYTE
EXTRN	_unp_total:WORD
UNPACK_TEXT	SEGMENT

; unpack_init(): start unpacking the resource open in res_handle: read
; the size and the code tree.
	PUBLIC	_unpack_init
_unpack_init	PROC FAR
	push	bp
	push	si
	push	di
	call	_refill
	lodsw
	mov	WORD PTR _unp_left,ax
	lodsw
	mov	WORD PTR _unp_left+2,ax
	mov	ax,ds
	mov	es,ax
	mov	di,OFFSET DGROUP:_unp_codes
	sub	ax,ax
	mov	cx,200h
	rep	stosw
	lodsw
	xchg	al,ah
	sub	bx,bx
	mov	cl,10h
	sub	dx,dx
	call	_read_tree
	mov	WORD PTR _unp_pos,si
	mov	WORD PTR _unp_bits,ax
	mov	BYTE PTR _unp_nbits,cl
	call	_build_tables
	pop	di
	pop	si
	pop	bp
	retf
_unpack_init	ENDP

; Read a subtree (bx = depth, dx = code so far); leaves fill unp_codes.
	PUBLIC	_read_tree
_read_tree	PROC NEAR
	call	_next_bit
	jb	leaf
	shl	dx,1
	inc	bx
	call	_read_tree
	or	dl,1
	call	_read_tree
	shr	dx,1
	dec	bx
	ret
leaf:
	call	_read_bits8
	add	di,di
	add	di,di
	add	di,OFFSET DGROUP:_unp_codes
	mov	WORD PTR [di],dx
	mov	WORD PTR [di+2],bx
	cmp	bx,10h
	jle	tree_ok
	call	_bad_data
tree_ok:
	ret
_read_tree	ENDP

; di = the next 8 bits.
	PUBLIC	_read_bits8
_read_bits8	PROC NEAR
	sub	di,di
	mov	ch,8
bits8_loop:
	call	_next_bit
	rcl	di,1
	dec	ch
	jne	bits8_loop
	ret
_read_bits8	ENDP

; The next bit into the carry flag (ax holds the bits, cl how many).
	PUBLIC	_next_bit
_next_bit	PROC NEAR
	or	cl,cl
	je	next_word
	dec	cl
	shl	ax,1
	ret
next_word:
	cmp	si,OFFSET DGROUP:_unp_bits
	je	next_buf
	lodsw
	xchg	al,ah
	mov	cl,0Fh
	shl	ax,1
	ret
next_buf:
	call	_refill
	lodsw
	xchg	al,ah
	mov	cl,0Fh
	shl	ax,1
	ret
_next_bit	ENDP

; Build unp_fast and unp_long from unp_codes.
	PUBLIC	_build_tables
_build_tables	PROC NEAR
	mov	bx,OFFSET DGROUP:_unp_codes
	mov	bp,OFFSET DGROUP:_unp_long
	mov	cx,8
	mov	ax,ds
	mov	es,ax
fast_entry:
	mov	al,BYTE PTR [bx+2]
	or	al,al
	je	fast_next
	cmp	al,cl
	jg	long_codes
	mov	dl,al
	sub	cl,al
	inc	cl
	inc	cl
	sub	ax,ax
	mov	al,BYTE PTR [bx]
	shl	ax,cl
	mov	di,OFFSET DGROUP:_unp_fast
	add	di,ax
	mov	BYTE PTR [di],dl
	mov	BYTE PTR [di+1],ch
	mov	WORD PTR [di+2],0
	mov	dl,ch
	sub	ch,ch
	dec	cl
	dec	cl
	mov	ax,1
	shl	ax,cl
	mov	cx,ax
	dec	cx
	je	fast_done
	mov	si,di
	add	di,4
	shl	cx,1
	rep	movsw
fast_done:
	mov	ch,dl
	mov	cl,8
fast_next:
	add	bx,4
	inc	ch
	jne	fast_entry
	ret
long_codes:
	push	bx
	push	cx
	mov	dx,WORD PTR [bx]
	mov	cl,10h
	sub	cl,al
	shl	dx,cl
	mov	BYTE PTR _unp_prefix,dh
	sub	ax,ax
	mov	al,dh
	shl	ax,1
	shl	ax,1
	mov	di,OFFSET DGROUP:_unp_fast
	add	di,ax
	mov	WORD PTR [di],0
	mov	WORD PTR [di+2],bp
long_entry:
	mov	al,BYTE PTR [bx+2]
	cmp	al,8
	jle	long_next
	mov	dx,WORD PTR [bx]
	mov	cl,10h
	sub	cl,al
	shl	dx,cl
	cmp	dh,BYTE PTR _unp_prefix
	jne	long_next
	mov	di,bp
	mov	BYTE PTR [di+1],dl
	mov	BYTE PTR [di+2],ch
	sub	al,8
	sub	ah,ah
	mov	BYTE PTR [di+3],al
	mov	si,OFFSET DGROUP:_unp_masks
	add	si,ax
	mov	al,BYTE PTR [si]
	mov	BYTE PTR [di],al
	mov	WORD PTR [bx+2],0
	add	bp,4
long_next:
	add	bx,4
	inc	ch
	jne	long_entry
	pop	cx
	pop	bx
	jmp	fast_entry
_build_tables	ENDP

; long unpack_file(char far *dst, long n): unpack up to n bytes (n under
; 64K) to dst; returns how many.
	PUBLIC	_unpack_file
_unpack_file	PROC FAR
	push	bp
	mov	bp,sp
	push	si
	push	di
	mov	ax,WORD PTR [bp+0Ah]
	mov	dx,WORD PTR [bp+0Ch]
	or	dx,dx
	je	size_ok
	call	_bad_data
size_ok:
	cmp	ax,WORD PTR _unp_left
	jbe	size_set
	cmp	dx,WORD PTR _unp_left+2
	jb	size_set
	mov	ax,WORD PTR _unp_left
	mov	dx,WORD PTR _unp_left+2
size_set:
	sub	WORD PTR _unp_left+2,dx
	sbb	WORD PTR _unp_left,ax
	mov	WORD PTR _unp_total,ax
	mov	WORD PTR _unp_count,ax
	les	di,DWORD PTR [bp+6]
	mov	si,WORD PTR _unp_pos
	call	_load_bits
	jmp	SHORT file_decode
file_done:
	mov	WORD PTR _unp_pos,si
	mov	WORD PTR _unp_bits,dx
	mov	cl,ch
	sub	ch,ch
	mov	WORD PTR _unp_nbits,cx
	pop	di
	pop	si
	pop	bp
	sub	dx,dx
	mov	ax,WORD PTR _unp_total
	retf
_unpack_file	ENDP

; The decoding loop of unpack_file.
	PUBLIC	_decode_next
_decode_next	PROC NEAR
	dec	WORD PTR _unp_count
	je	file_done
file_decode:
	sub	bx,bx
	mov	bl,dh
	shl	bx,1
	shl	bx,1
	mov	ax,WORD PTR _unp_fast[bx]
	or	al,al
	je	file_long
	xchg	al,ah
	stosb
	or	di,di
	jne	file_shift
	mov	di,es
	add	di,1000h
	mov	es,di
	sub	di,di
file_shift:
	mov	cl,ah
	rol	dx,cl
	sub	ch,cl
file_more:
	cmp	ch,8
	jge	_decode_next
	mov	cl,ch
	rol	dx,cl
	lodsb
	mov	dh,al
	ror	dx,cl
	add	ch,8
	cmp	si,OFFSET DGROUP:_unp_bits
	jne	_decode_next
	call	_refill
	jmp	_decode_next
file_long:
	mov	dh,dl
	mov	cl,ch
	sub	cl,8
	rol	dx,cl
	lodsb
	cmp	si,OFFSET DGROUP:_unp_bits
	jne	file_long_bits
	call	_refill
file_long_bits:
	mov	dh,al
	ror	dx,cl
	mov	bx,WORD PTR _unp_fast[bx+2]
file_search:
	mov	ax,WORD PTR [bx]
	and	al,dh
	cmp	al,ah
	je	file_found
	add	bx,4
	jmp	file_search
file_found:
	mov	ax,WORD PTR [bx+2]
	stosb
	or	di,di
	jne	file_long_shift
	mov	di,es
	add	di,1000h
	mov	es,di
	sub	di,di
file_long_shift:
	mov	cl,ah
	rol	dx,cl
	sub	ch,ah
	jmp	file_more
	push	bp
_decode_next	ENDP

; Unused: unpack to a buffer, adding the bytes into unp_sum and padding
; to a word every count bytes.
	PUBLIC	_unpack_sum
_unpack_sum	PROC NEAR
	mov	bp,sp
	push	si
	push	di
	mov	ax,WORD PTR [bp+8]
	mov	dx,WORD PTR [bp+0Ah]
	or	dx,dx
	je	sum_size_ok
	call	_bad_data
sum_size_ok:
	cmp	ax,WORD PTR _unp_left
	jbe	sum_size_set
	cmp	dx,WORD PTR _unp_left+2
	jb	sum_size_set
	mov	ax,WORD PTR _unp_left
	mov	dx,WORD PTR _unp_left+2
sum_size_set:
	sub	WORD PTR _unp_left+2,dx
	sbb	WORD PTR _unp_left,ax
	mov	WORD PTR _unp_total,ax
	mov	WORD PTR _unp_count,ax
	les	di,DWORD PTR [bp+4]
	mov	si,WORD PTR _unp_pos
	mov	bp,WORD PTR [bp+0Ch]
	mov	WORD PTR _unp_total,bp
	call	_load_bits
	jmp	SHORT sum_decode
sum_done:
	mov	WORD PTR _unp_pos,si
	mov	WORD PTR _unp_bits,dx
	mov	cl,ch
	sub	ch,ch
	mov	WORD PTR _unp_nbits,cx
	mov	ax,di
	mov	dx,es
	pop	di
	pop	si
	pop	bp
	ret
_unpack_sum	ENDP

; The decoding loop of unpack_sum.
	PUBLIC	_sum_next
_sum_next	PROC NEAR
	mov	BYTE PTR es:[di],0
	mov	ax,WORD PTR _unp_total
	mov	bp,ax
	and	ax,1
	je	sum_loop
	add	di,ax
	jne	sum_loop
	mov	di,es
	add	di,1000h
	mov	es,di
	sub	di,di
	jmp	SHORT sum_loop
sum_count:
	dec	bp
	je	_sum_next
sum_loop:
	dec	WORD PTR _unp_count
	je	sum_done
sum_decode:
	sub	bx,bx
	mov	bl,dh
	shl	bx,1
	shl	bx,1
	mov	ax,WORD PTR _unp_fast[bx]
	or	al,al
	je	sum_long
	xchg	al,ah
	stosb
	add	BYTE PTR _unp_sum,al
	or	di,di
	jne	sum_shift
	mov	di,es
	add	di,1000h
	mov	es,di
	sub	di,di
sum_shift:
	mov	cl,ah
	rol	dx,cl
	sub	ch,cl
sum_more:
	cmp	ch,8
	jge	sum_count
	mov	cl,ch
	rol	dx,cl
	lodsb
	mov	dh,al
	ror	dx,cl
	add	ch,8
	cmp	si,OFFSET DGROUP:_unp_bits
	jne	sum_count
	call	_refill
	jmp	sum_count
sum_long:
	mov	dh,dl
	mov	cl,ch
	sub	cl,8
	rol	dx,cl
	lodsb
	cmp	si,OFFSET DGROUP:_unp_bits
	jne	sum_long_bits
	call	_refill
sum_long_bits:
	mov	dh,al
	ror	dx,cl
	mov	bx,WORD PTR _unp_fast[bx+2]
sum_search:
	mov	ax,WORD PTR [bx]
	and	al,dh
	cmp	al,ah
	je	sum_found
	add	bx,4
	jmp	sum_search
sum_found:
	mov	ax,WORD PTR [bx+2]
	stosb
	add	BYTE PTR _unp_sum,al
	or	di,di
	jne	sum_long_shift
	mov	di,es
	add	di,1000h
	mov	es,di
	sub	di,di
sum_long_shift:
	mov	cl,ah
	rol	dx,cl
	sub	ch,ah
	jmp	sum_more
	pop	dx
_sum_next	ENDP

; Unused: refill and restart the bit buffer (called with a return
; address and a count on the stack).
	PUBLIC	_restart_bits
_restart_bits	PROC NEAR
	pop	cx
	push	si
	call	_refill
	lodsw
	xchg	al,ah
	rol	ax,cl
	sub	cx,10h
	neg	cx
	mov	WORD PTR _unp_bits,ax
	mov	WORD PTR _unp_nbits,cx
	mov	WORD PTR _unp_pos,si
	mov	BYTE PTR _unp_sum,0
	pop	si
	sub	sp,2
	jmp	dx
_restart_bits	ENDP

; Load the bit buffer for decoding: dx, ch and si.
	PUBLIC	_load_bits
_load_bits	PROC NEAR
	mov	dx,WORD PTR _unp_bits
	mov	cx,WORD PTR _unp_nbits
	cmp	cl,8
	jg	bits_done
	rol	dx,cl
	mov	si,WORD PTR _unp_pos
	cmp	si,OFFSET DGROUP:_unp_bits
	jne	bits_byte
	call	_refill
bits_byte:
	lodsb
	mov	dh,al
	cmp	si,OFFSET DGROUP:_unp_bits
	jne	bits_have
	call	_refill
bits_have:
	ror	dx,cl
	add	cl,8
bits_done:
	mov	ch,cl
	ret
_load_bits	ENDP

; Refill unp_buf (512 bytes) from the file, or from memory; si = unp_buf.
	PUBLIC	_refill
_refill	PROC NEAR
	cmp	BYTE PTR _unp_from_mem,0
	jne	from_memory
	push	es
	push	ax
	push	bx
	push	cx
	push	dx
	sub	ax,ax
	push	ax
	mov	ax,200h
	push	ax
	push	ds
	mov	ax,OFFSET DGROUP:_unp_buf
	mov	si,ax
	push	ax
	call	FAR PTR _read_chunk
	add	sp,8
	pop	dx
	pop	cx
	pop	bx
	pop	ax
	pop	es
	ret
_refill	ENDP

; Called on bad data: a breakpoint (left from debugging), then it runs
; on into the memory refill below.
	PUBLIC	_bad_data
_bad_data	PROC NEAR
	int	3
from_memory:
	push	es
	push	ds
	push	ax
	push	cx
	push	di
	mov	ax,WORD PTR _unp_mem
	mov	si,ax
	mov	cl,4
	shr	ax,cl
	add	ax,WORD PTR _unp_mem+2
	mov	ds,ax
	and	si,0Fh
	mov	ax,DGROUP
	mov	es,ax
	ASSUME	ES: DGROUP
	mov	di,OFFSET DGROUP:_unp_buf
	mov	cx,100h
	rep	movsw
	mov	WORD PTR es:_unp_mem,si
	mov	WORD PTR es:_unp_mem+2,ds
	ASSUME	ES: NOTHING
	mov	si,OFFSET DGROUP:_unp_buf
	pop	di
	pop	cx
	pop	ax
	pop	ds
	pop	es
	ret
_bad_data	ENDP

; Unused: take the input from the far pointer on the stack from now on.
	PUBLIC	_src_memory
_src_memory	PROC NEAR
	pop	cx
	pop	WORD PTR _unp_mem
	pop	WORD PTR _unp_mem+2
	mov	BYTE PTR _unp_from_mem,1
	sub	sp,4
	jmp	cx
_src_memory	ENDP

; Unused: take the input from the file again.
	PUBLIC	_src_file
_src_file	PROC NEAR
	mov	BYTE PTR _unp_from_mem,0
	ret
_src_file	ENDP

UNPACK_TEXT	ENDS
END
