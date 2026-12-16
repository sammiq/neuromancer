; Using items from the inventory: checks, the handlers per kind of item,
; erasing software, and the item messages: CS:D846-DA65.
; Hand-written assembly (MASM 5.0).  Names are provisional; text is the
; game's own, referred to by address.
;
; Register conventions: si points at the item record (id, data...) in
; use_item and the handlers it calls; bl carries a message number times 2
; into item_message.

	TITLE	items.asm
	NAME	ITEMS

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
EXTRN	_close_window:NEAR
EXTRN	_confirm:NEAR
EXTRN	_link_connect:NEAR
EXTRN	_cur_index:WORD
EXTRN	_cur_item:BYTE
EXTRN	_cyber_handlers:WORD
EXTRN	_deck_slots:BYTE
EXTRN	_draw_lines:NEAR
EXTRN	_in_cyber:BYTE
EXTRN	_inv_check2:NEAR
EXTRN	_item_flags:BYTE
EXTRN	_item_msgs:WORD
EXTRN	_jack_in:NEAR
EXTRN	_levels:BYTE
EXTRN	_link_mode:WORD
EXTRN	_menu_lock:WORD
EXTRN	_open_window:NEAR
EXTRN	_panel_blank:NEAR
EXTRN	_panel_flag:BYTE
EXTRN	_pick_item:NEAR
EXTRN	_rand:NEAR
EXTRN	_soft_handlers:WORD
EXTRN	_target_mode:BYTE
EXTRN	_toggle_flag:BYTE
EXTRN	_txt_erase:BYTE
EXTRN	_use_class:BYTE
EXTRN	_use_handlers:WORD
EXTRN	_use_kind:BYTE
EXTRN	_wait_release:NEAR
_TEXT	SEGMENT

; int use_item(struct item *it): try to use the item; returns 1 if the
; inventory should close.  item_flags[id]: bit 7 selects one of the
; use_handlers by the low nibble (bits 4-6, times 2, go in bl); else bits
; 4-5 are the class (0 link, 10h cyberspace, 20h software), the low
; nibble the kind.  Each use first beats rand() against it->data[1].
	PUBLIC	_use_item
_use_item	PROC NEAR
	push	bp
	mov	bp,sp
	push	si
	push	di
	mov	si,WORD PTR [bp+4]
	mov	bl,BYTE PTR [si]
	mov	al,BYTE PTR _cur_item
	cmp	al,7Fh
	je	no_use
	sub	bh,bh
	mov	al,BYTE PTR _item_flags[bx]
	cmp	al,0FFh
	je	no_use
	push	ax
	call	_rand
	cmp	al,BYTE PTR [si+2]
	pop	ax
	jae	roll_ok
	and	al,0C0h
	jne	failed
	mov	bl,4
	call	_item_message
	call	_close_window
	mov	ax,1
	jmp	done
failed:
	mov	bl,2
	call	_item_message
	sub	ax,ax
	jmp	done
no_use:
	mov	bl,0
	call	_item_message
	sub	ax,ax
	jmp	done
roll_ok:
	push	ax
	and	al,0Fh
	mov	BYTE PTR _use_kind,al
	pop	ax
	push	ax
	and	al,30h
	mov	BYTE PTR _use_class,al
	pop	ax
	or	al,al
	jns	not_targeted
	shl	al,1
	mov	bl,al
	mov	al,BYTE PTR _use_kind
	shl	al,1
	mov	dl,al
	sub	dh,dh
	mov	di,dx
	call	WORD PTR _use_handlers[di]
	jmp	done
not_targeted:
	mov	al,BYTE PTR _use_class
	cmp	al,10h
	jne	class_not_10
	jmp	cyber_use
class_not_10:
	cmp	al,20h
	je	soft_use
	mov	al,BYTE PTR _use_kind
	or	al,al
	je	check_room
	mov	al,BYTE PTR _target_mode
	or	al,al
	js	check_room
	mov	bl,0
	call	_item_message
	call	_close_window
	mov	ax,1
	jmp	done
check_room:
	call	_inv_check2
	or	ax,ax
	jne	room_ok
	mov	bl,6
	call	_item_message
	call	_close_window
	mov	ax,1
	jmp	done
room_ok:
	call	_close_window
	mov	al,BYTE PTR _panel_flag
	or	al,al
	jne	busy
	mov	al,BYTE PTR _use_kind
	or	al,al
	je	connect_link
	call	_jack_in
	mov	ax,1
	jmp	done
connect_link:
	mov	BYTE PTR _in_cyber,2
	push	si
	inc	BYTE PTR _panel_flag
	call	_link_connect
	dec	BYTE PTR _panel_flag
	pop	ax
	mov	ax,1
	jmp	done
busy:
	sub	ax,ax
	jmp	done
soft_use:
	mov	di,OFFSET DGROUP:_soft_handlers
	mov	al,BYTE PTR _in_cyber
	cmp	al,1
	je	by_kind
	mov	bl,8
	call	_item_message
	call	_close_window
	mov	ax,1
	jmp	done
cyber_use:
	mov	al,BYTE PTR [si]
	cmp	al,18h
	je	id_18
	cmp	WORD PTR _menu_lock,0
	jne	cyber_table
	mov	bl,0Ah
	jmp	SHORT refuse
id_18:
	mov	bl,0
refuse:
	call	_item_message
	call	_close_window
	mov	ax,1
	jmp	done
cyber_table:
	mov	di,OFFSET DGROUP:_cyber_handlers
by_kind:
	mov	al,BYTE PTR _use_kind
index_loop:
	dec	al
	js	call_handler
	add	di,2
	jmp	index_loop
call_handler:
	call	_close_window
	push	si
	mov	di,WORD PTR [di]
	call	di
	pop	ax
done:
	pop	di
	pop	si
	pop	bp
	ret
_use_item	ENDP

; Handler 0: note the target mode, then pick an item to use it on.
	PUBLIC	_use_on_target
_use_on_target	PROC NEAR
	mov	BYTE PTR _target_mode,bl
	call	_close_window
; inv_use(): pick an item from the inventory and use it.
	PUBLIC	_inv_use
_inv_use	LABEL	NEAR
	mov	ax,3
	push	ax
	call	_open_window
	pop	ax
	mov	ax,4
	push	ax
	mov	ax,1
	push	ax
	call	_pick_item
	add	sp,4
	cmp	al,0FFh
	jne	picked
	call	_close_window
	mov	ax,1
	ret
picked:
	mov	bx,OFFSET DGROUP:_deck_slots
	mov	ax,WORD PTR _cur_index
	shl	ax,1
	shl	ax,1
	add	ax,bx
	push	ax
	call	_use_item
	pop	bx
	ret
_use_on_target	ENDP

; erase_soft(): pick pieces of software to erase, asking each time.
	PUBLIC	_erase_soft
_erase_soft	PROC NEAR
	mov	ax,4
	push	ax
	mov	ax,1
	push	ax
	call	_pick_item
	add	sp,4
	cmp	al,0FFh
	jne	erase_pick
	mov	al,BYTE PTR _link_mode
	or	al,al
	jne	erase_done		; (does nothing)
erase_done:
	mov	ax,1
	ret
erase_pick:
	mov	dl,BYTE PTR _cur_item
	push	dx
	mov	BYTE PTR _cur_item,al
	mov	ax,1
	push	ax
	call	_panel_blank
	pop	ax
	mov	ax,8
	push	ax
	mov	ax,48h
	push	ax
	mov	ax,OFFSET DGROUP:_txt_erase
	push	ax
	call	_draw_lines
	add	sp,6
	call	_confirm
	pop	dx
	mov	BYTE PTR _cur_item,dl
	or	ax,ax
	je	_erase_soft
	mov	bx,WORD PTR _cur_index
	shl	bx,1
	shl	bx,1
	add	bx,OFFSET DGROUP:_deck_slots
	mov	BYTE PTR [bx],0FFh
	jmp	_erase_soft
_erase_soft	ENDP

; Handler 1: used up; clears the matching entry of levels.
	PUBLIC	_use_consumable
_use_consumable	PROC NEAR
	mov	al,BYTE PTR [si]
	mov	BYTE PTR [si],0FFh
	sub	al,43h
	mov	bx,OFFSET DGROUP:_levels
	sub	ah,ah
	add	bx,ax
	mov	BYTE PTR [bx],ah
	mov	bl,10h
	call	_item_message
	sub	ax,ax
	ret
_use_consumable	ENDP

; Handler 2: switches toggle_flag, saying which way.
	PUBLIC	_toggle_item
_toggle_item	PROC NEAR
	mov	al,BYTE PTR _toggle_flag
	xor	al,1
	mov	BYTE PTR _toggle_flag,al
	add	al,6
	shl	al,1
	mov	bl,al
	call	_item_message
	sub	ax,ax
	ret
_toggle_item	ENDP

; item_message (bl = message * 2): show item_msgs[bl/2] in the panel and
; wait for the button to be released.
	PUBLIC	_item_message
_item_message	PROC NEAR
	sub	bh,bh
	push	bx
	mov	ax,1
	push	ax
	call	_panel_blank
	pop	ax
	pop	bx
	mov	ax,10h
	push	ax
	mov	ax,8
	push	ax
	push	WORD PTR _item_msgs[bx]
	call	_draw_lines
	add	sp,6
	call	_wait_release
	ret
_item_message	ENDP

_TEXT	ENDS
END
