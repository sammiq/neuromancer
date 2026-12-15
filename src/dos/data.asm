; The game's initialised near data (_DATA in DGROUP, DS:0042-4CF9), in the
; original's link order.  Hand-written as data (MASM 5.0), spliced by
; tools/scripts/gen_blob_asm.py; names are provisional.
;
; Written out: structure, zeros, pointers, scalar initial values and
; computed tables (masks, opcodes).  Game content -- text, maps, tables of
; game data -- is "name ORIGINAL" (the whole object) or "ORIGINAL n" (its
; next n bytes): the build reads those from src/dos/content/data.inc,
; which is exported once from the user's own NEURO.EXE and never committed.

	TITLE	data.asm
	NAME	DATA

_TEXT	SEGMENT  BYTE PUBLIC 'CODE'
EXTRN	_blit_copy:NEAR
EXTRN	_blit_mask:NEAR
EXTRN	_blit_mask_odd:NEAR
EXTRN	_blit_xlat:NEAR
EXTRN	_blit_xlat_odd:NEAR
EXTRN	_ice_c2ba:NEAR
EXTRN	_ice_c3e0:NEAR
EXTRN	_ice_c489:NEAR
EXTRN	_ice_c633:NEAR
EXTRN	_ice_c68c:NEAR
EXTRN	_ice_c824:NEAR
EXTRN	_ice_c9cf:NEAR
EXTRN	_ice_caf2:NEAR
EXTRN	_ice_cb6b:NEAR
EXTRN	_ice_cbd3:NEAR
EXTRN	_ice_cbe3:NEAR
EXTRN	_ice_cc5d:NEAR
EXTRN	_ice_cc5e:NEAR
EXTRN	_show_password:NEAR
EXTRN	_toggle_item:NEAR
EXTRN	_use_consumable:NEAR
EXTRN	_use_on_target:NEAR
_TEXT	ENDS
CURSOR_DATA	SEGMENT  PARA PUBLIC 'FAR_DATA'
EXTRN	_cursor_sprite:BYTE
CURSOR_DATA	ENDS
IMAGES_DATA	SEGMENT  PARA PUBLIC 'FAR_DATA'
EXTRN	_walk_images:BYTE
IMAGES_DATA	ENDS
DGROUP	GROUP	_DATA
_DATA	SEGMENT  WORD PUBLIC 'DATA'
EXTRN	_drv_cga:BYTE
EXTRN	_drv_comp:BYTE
EXTRN	_drv_ega:BYTE
EXTRN	_drv_tandy:BYTE
EXTRN	_drv_vga:BYTE
EXTRN	_s7_answer0:BYTE
EXTRN	_s7_answer1:BYTE
EXTRN	_s7_answer10:BYTE
EXTRN	_s7_answer11:BYTE
EXTRN	_s7_answer12:BYTE
EXTRN	_s7_answer13:BYTE
EXTRN	_s7_answer14:BYTE
EXTRN	_s7_answer15:BYTE
EXTRN	_s7_answer16:BYTE
EXTRN	_s7_answer17:BYTE
EXTRN	_s7_answer18:BYTE
EXTRN	_s7_answer19:BYTE
EXTRN	_s7_answer2:BYTE
EXTRN	_s7_answer3:BYTE
EXTRN	_s7_answer4:BYTE
EXTRN	_s7_answer5:BYTE
EXTRN	_s7_answer6:BYTE
EXTRN	_s7_answer7:BYTE
EXTRN	_s7_answer8:BYTE
EXTRN	_s7_answer9:BYTE
EXTRN	_s7_word0:BYTE
EXTRN	_s7_word1:BYTE
EXTRN	_s7_word10:BYTE
EXTRN	_s7_word11:BYTE
EXTRN	_s7_word12:BYTE
EXTRN	_s7_word13:BYTE
EXTRN	_s7_word14:BYTE
EXTRN	_s7_word15:BYTE
EXTRN	_s7_word16:BYTE
EXTRN	_s7_word17:BYTE
EXTRN	_s7_word18:BYTE
EXTRN	_s7_word19:BYTE
EXTRN	_s7_word2:BYTE
EXTRN	_s7_word3:BYTE
EXTRN	_s7_word4:BYTE
EXTRN	_s7_word5:BYTE
EXTRN	_s7_word6:BYTE
EXTRN	_s7_word7:BYTE
EXTRN	_s7_word8:BYTE
EXTRN	_s7_word9:BYTE
EXTRN	_setup_str0:BYTE
EXTRN	_setup_str1:BYTE
EXTRN	_setup_str2:BYTE
EXTRN	_setup_str3:BYTE
EXTRN	_setup_str4:BYTE
EXTRN	_setup_str5:BYTE
EXTRN	_setup_str6:BYTE
EXTRN	_setup_str7:BYTE
EXTRN	_setup_str8:BYTE
EXTRN	_text_lines:BYTE
EXTRN	_thing_msg0:BYTE
EXTRN	_thing_msg1:BYTE
EXTRN	_thing_msg10:BYTE
EXTRN	_thing_msg2:BYTE
EXTRN	_thing_msg3:BYTE
EXTRN	_thing_msg4:BYTE
EXTRN	_thing_msg5:BYTE
EXTRN	_thing_msg6:BYTE
EXTRN	_thing_msg7:BYTE
EXTRN	_thing_msg8:BYTE
EXTRN	_thing_msg9:BYTE

; video driver files, by video_mode
_drv_names	LABEL	WORD
	dw	OFFSET _drv_cga, OFFSET _drv_comp, OFFSET _drv_ega, OFFSET _drv_vga
	dw	OFFSET _drv_tandy
_cur_room	db	-1, 0
_visited	db	8 dup (0)
_trade_price	ORIGINAL
_trade_item	ORIGINAL
_anim_count	dw	0
_anim_delay	dw	0
_anim_last	dd	0
_nib_tbl0	ORIGINAL
_nib_tbl1	ORIGINAL
_res_neuro1	ORIGINAL
_res_neuro2	ORIGINAL
_paused	dw	0
_res_error	dw	0
_missing_files	dw	0
_cur_drive	dw	0
_disk_req	dw	0, 0, 0, 1, 1, 0, 0
_walk_locked	dw	12 dup (0)
_cyber_map	ORIGINAL
_site_pos_fb	ORIGINAL
_site_pos_lr	ORIGINAL
_ice_tune0	ORIGINAL
_ice_tune1	ORIGINAL
_ice_tune2	ORIGINAL
_ice_tune3	ORIGINAL
_ice_tunes	LABEL	WORD
	dw	OFFSET _ice_tune0, OFFSET _ice_tune1, OFFSET _ice_tune2, OFFSET _ice_tune3
_last_key	dw	0
_sound_on	dw	1
_mouse_x	dw	160
_mouse_y	dw	100
_last_tick	dd	0
_clock_tick	dd	0
_walk_dir	dw	2
_cur_dir	dw	2
_walk_step_no	dw	0
; the player's walking animations: four sequences of eight frames
; (dx, dy, image, delay; provisional), each image in _walk_images
_walk_enter	dw	0
_walk_seq0	LABEL	BYTE
	ORIGINAL 4
	dd	_walk_images
	ORIGINAL 2
	ORIGINAL 4
	dd	_walk_images
	ORIGINAL 2
	ORIGINAL 4
	dd	_walk_images
	ORIGINAL 2
	ORIGINAL 4
	dd	_walk_images
	ORIGINAL 2
	ORIGINAL 4
	dd	_walk_images
	ORIGINAL 2
	ORIGINAL 4
	dd	_walk_images
	ORIGINAL 2
	ORIGINAL 4
	dd	_walk_images
	ORIGINAL 2
	ORIGINAL 4
	dd	_walk_images
	ORIGINAL 2
_walk_seq1	LABEL	BYTE
	ORIGINAL 4
	dd	_walk_images
	ORIGINAL 2
	ORIGINAL 4
	dd	_walk_images
	ORIGINAL 2
	ORIGINAL 4
	dd	_walk_images
	ORIGINAL 2
	ORIGINAL 4
	dd	_walk_images
	ORIGINAL 2
	ORIGINAL 4
	dd	_walk_images
	ORIGINAL 2
	ORIGINAL 4
	dd	_walk_images
	ORIGINAL 2
	ORIGINAL 4
	dd	_walk_images
	ORIGINAL 2
	ORIGINAL 4
	dd	_walk_images
	ORIGINAL 2
_walk_seq2	LABEL	BYTE
	ORIGINAL 4
	dd	_walk_images
	ORIGINAL 2
	ORIGINAL 4
	dd	_walk_images
	ORIGINAL 2
	ORIGINAL 4
	dd	_walk_images
	ORIGINAL 2
	ORIGINAL 4
	dd	_walk_images
	ORIGINAL 2
	ORIGINAL 4
	dd	_walk_images
	ORIGINAL 2
	ORIGINAL 4
	dd	_walk_images
	ORIGINAL 2
	ORIGINAL 4
	dd	_walk_images
	ORIGINAL 2
	ORIGINAL 4
	dd	_walk_images
	ORIGINAL 2
_walk_seq3	LABEL	BYTE
	ORIGINAL 4
	dd	_walk_images
	ORIGINAL 2
	ORIGINAL 4
	dd	_walk_images
	ORIGINAL 2
	ORIGINAL 4
	dd	_walk_images
	ORIGINAL 2
	ORIGINAL 4
	dd	_walk_images
	ORIGINAL 2
	ORIGINAL 4
	dd	_walk_images
	ORIGINAL 2
	ORIGINAL 4
	dd	_walk_images
	ORIGINAL 2
	ORIGINAL 4
	dd	_walk_images
	ORIGINAL 2
	ORIGINAL 4
	dd	_walk_images
	ORIGINAL 2
_walk_anim	LABEL	WORD
	dw	OFFSET _walk_seq0, OFFSET _walk_seq1, OFFSET _walk_seq2, OFFSET _walk_seq3
_walk_frames	dw	8, 8, 8, 8
_delay_end	dd	0
_scroll_speed	dw	2
_screen_regions	ORIGINAL
_options_regions	ORIGINAL
_check_shift	ORIGINAL
_check_row	ORIGINAL
_check_codes	ORIGINAL
_bank_regions	ORIGINAL
_list_exit_region	ORIGINAL
_list_more_region	ORIGINAL
_database_regions	ORIGINAL
_names_regions	ORIGINAL
_inv_exit_region	ORIGINAL
_slot_limit	ORIGINAL
_pick_exit_region	ORIGINAL
_pick_more_region	ORIGINAL
_sure_regions	ORIGINAL
_upgrade_names	ORIGINAL
_upgrade_price0	ORIGINAL
_upgrade_resale	ORIGINAL
_upgrade_price1	ORIGINAL
_upgrade_value	ORIGINAL
_thing_msgs	LABEL	WORD
	dw	OFFSET _thing_msg0, OFFSET _thing_msg1, OFFSET _thing_msg2, OFFSET _thing_msg3
	dw	OFFSET _thing_msg4, OFFSET _thing_msg5, OFFSET _thing_msg6, OFFSET _thing_msg7
	dw	OFFSET _thing_msg8, OFFSET _thing_msg9, OFFSET _thing_msg10
_thing_msg_index	ORIGINAL
_soft_power	ORIGINAL
_s7_words	LABEL	WORD
	dw	OFFSET _s7_word0, OFFSET _s7_word1, OFFSET _s7_word2, OFFSET _s7_word3
	dw	OFFSET _s7_word4, OFFSET _s7_word5, OFFSET _s7_word6, OFFSET _s7_word7
	dw	OFFSET _s7_word8, OFFSET _s7_word9, OFFSET _s7_word10, OFFSET _s7_word11
	dw	OFFSET _s7_word12, OFFSET _s7_word13, OFFSET _s7_word14, OFFSET _s7_word15
	dw	OFFSET _s7_word16, OFFSET _s7_word17, OFFSET _s7_word18, OFFSET _s7_word19
_s7_answers	LABEL	WORD
	dw	OFFSET _s7_answer0, OFFSET _s7_answer1, OFFSET _s7_answer2, OFFSET _s7_answer3
	dw	OFFSET _s7_answer4, OFFSET _s7_answer5, OFFSET _s7_answer6, OFFSET _s7_answer7
	dw	OFFSET _s7_answer8, OFFSET _s7_answer9, OFFSET _s7_answer10, OFFSET _s7_answer11
	dw	OFFSET _s7_answer12, OFFSET _s7_answer13, OFFSET _s7_answer14, OFFSET _s7_answer15
	dw	OFFSET _s7_answer16, OFFSET _s7_answer17, OFFSET _s7_answer18, OFFSET _s7_answer19
_s7_need	ORIGINAL
_script_base	dw	OFFSET _text_lines
_cur_site	dw	OFFSET _text_lines
_pw_msg	ORIGINAL
_site_room	ORIGINAL
_site_xpos	ORIGINAL
_site_pos	ORIGINAL
_pos_x	ORIGINAL
_pos_y	ORIGINAL
_ice_blank	ORIGINAL
_ice_2529	db	0
_ice_252a	db	0
_ice_252b	db	1
_ice_252c	db	1
; ICE images: the cursor sprite until loaded
_ice_252d	db	0
	dd	_cursor_sprite
	dd	_cursor_sprite
	dd	_cursor_sprite
	dd	_cursor_sprite
	dd	_cursor_sprite
	dd	_cursor_sprite
_ice_hi	LABEL	DWORD
	dd	_cursor_sprite
	dd	_cursor_sprite
	dd	_cursor_sprite
_ice_lo	LABEL	DWORD
	dd	_cursor_sprite
	dd	_cursor_sprite
	dd	_cursor_sprite
_ice_left	LABEL	DWORD
	dd	_cursor_sprite
	dd	_cursor_sprite
	dd	_cursor_sprite
_ice_right	LABEL	DWORD
	dd	_cursor_sprite
	dd	_cursor_sprite
	dd	_cursor_sprite
_dir_dx	dw	0, 4, 0, -4
_dir_dy	dw	4, 0, -4, 0
_site_w	ORIGINAL
_cyber_flip	dw	0
_ice_odds	ORIGINAL
_ice_2592	dw	0
_ice_mask	db	0FEh, 0FCh, 0F8h, 0F0h, 0E0h, 0C0h, 80h, 0
_ice_lvls	ORIGINAL
_ice_odds2	ORIGINAL
_ice_25aa	ORIGINAL
_ice_25b4	dw	0
_unp_buf	db	512 dup (0)
_unp_bits	dw	0
_unp_nbits	dw	0
_unp_pos	dw	0
_unp_left	dd	0
_unp_codes	dw	512 dup (0)
_unp_fast	dw	512 dup (0)
_unp_long	dw	1514 dup (0)
_save_area	db	44 dup (0)
_unp_masks	db	0, 80h, 0C0h, 0E0h, 0F0h, 0F8h, 0FCh, 0FEh, 0FFh
_unp_prefix	db	0
_unp_count	dw	0
_unp_total	dw	0
_unp_mem	dd	0
_unp_from_mem	db	0
_unp_sum	db	0
_layers	db	310 dup (0)
_save_area_end	db	64 dup (0)
_layers_end	dw	OFFSET _layers_end	; top of the layer stack (it grows down)
_dirty_x0	dw	0
_dirty_y0	dw	0
_dirty_x1	dw	0
_dirty_y1	dw	0
_dirty_w	dw	0
_dirty_h	dw	0
_lrect_x0	dw	0
_lrect_y0	dw	0
_lrect_x1	dw	0
_lrect_y1	dw	0
_lrect_w	dw	0
_lrect_h	dw	0
_cur_layer	dw	0
_lmask_tbl	dw	0FFFFh, 0FF0Fh, 0FF00h, 0F00h
_rmask_tbl	dw	0F0h, 0FFh, 0F0FFh, 0FFFFh
_src_ofs	dw	0
_dst_ofs	dw	0
_blit_src	dd	0
_blit_dst	dd	0
_mask_left	dw	0
_mask_right	dw	0
_src_skip	dw	0
_dst_skip	dw	0
_blit_words	dw	0
_blit_rows	dw	0
_blit_x	dw	0
_blit_mode	dw	0
; by a byte of two pixels: 0F0h/0Fh where a pixel is colour 0 (clear)
_mask_tbl	db	0FFh, 15 dup (0F0h)
	REPT	15
	db	0Fh, 15 dup (0)
	ENDM
_blit_jumps	dw	OFFSET _blit_mask, OFFSET _blit_mask_odd, OFFSET _blit_xlat
	dw	OFFSET _blit_xlat_odd, OFFSET _blit_copy, OFFSET _blit_copy
_fill_rows	dw	0
_colour_tbl	dw	0
_colour_step	dw	0
_colour_phase	db	2 dup (0)
_rows_left	dw	0
_item_msgs	LABEL	WORD
	dw	OFFSET _item_msg0, OFFSET _item_msg1, OFFSET _item_msg2, OFFSET _item_msg3
	dw	OFFSET _item_msg4, OFFSET _item_msg5, OFFSET _item_msg6, OFFSET _item_msg7
	dw	OFFSET _item_msg8
_item_msg0	ORIGINAL
_item_msg1	ORIGINAL
_item_msg2	ORIGINAL
_item_msg3	ORIGINAL
_item_msg4	ORIGINAL
_item_msg5	ORIGINAL
_item_msg6	ORIGINAL
_item_msg7	ORIGINAL
_item_msg8	ORIGINAL
_txt_erase	ORIGINAL
_use_handlers	dw	OFFSET _use_on_target, OFFSET _use_consumable, OFFSET _toggle_item
_soft_handlers	LABEL	WORD
	dw	OFFSET _ice_c2ba, OFFSET _ice_c824, OFFSET _ice_c3e0, OFFSET _ice_c489
	dw	OFFSET _ice_c633, OFFSET _ice_c9cf, OFFSET _ice_caf2, OFFSET _ice_cb6b
	dw	OFFSET _ice_cbd3, OFFSET _ice_cc5e, OFFSET _ice_c68c, OFFSET _ice_c68c
	dw	OFFSET _ice_c2ba
_cyber_handlers	dw	OFFSET _show_password, OFFSET _ice_cbe3, OFFSET _ice_cc5d
_mouse_poll_fn	db	3 dup (0)
_old_int1b	dd	0
_room_objs	ORIGINAL
_room_tbl	ORIGINAL
_items	ORIGINAL
_deck_slots	ORIGINAL
_levels	ORIGINAL
_ice_42dc	ORIGINAL
_rec_tab1	ORIGINAL
_rec_tab2	ORIGINAL
_item_names	ORIGINAL
_item_flags	ORIGINAL
_item_room	ORIGINAL
_link_need	ORIGINAL
_link_names	ORIGINAL
_ice_48bd	LABEL	WORD
_ice_area	db	2 dup (0)
_ice_48bf	dw	0
_cyber_var1	dw	0
_ice_48c3	dw	0
_ice_pause	db	0
_ice_48c6	db	0
_ice_48c7	db	0
_ice_48c8	db	0
_ice_48c9	db	0
_ice_tick	db	0
_ice_48cb	db	0
_ice_48cc	db	0
_ice_48cd	db	0
_ice_48ce	db	0
_ice_count	db	0
_ice_flag	db	0
_ice_48d1	db	0
_ice_id	db	0
_ice_48d3	db	0
_ice_slots	LABEL	BYTE
_ice_48d4	db	0
_ice_state	db	0
_ice_spd	db	2 dup (0)
_ice_dir	db	2 dup (0)
_ice_48da	db	2 dup (0)
_ice_48dc	db	2 dup (0)
_ice_ptr	dw	2 dup (0)
_ice_fn	dw	2 dup (0)
_ice_48e6	db	0
_ice_48e7	db	0
_ice_48e8	db	0
_ice_48e9	db	2 dup (0)
_ice_48eb	db	0
_ice_uses	db	193 dup (0)
_ice_path	ORIGINAL
_ice_4a61	ORIGINAL
_ice_4afb	ORIGINAL
_jcc_ops	db	74h, 75h, 7Ch, 7Dh	; jz, jnz, jl, jge
_text_colors	ORIGINAL
_text_stride	dw	0
_text_back	dw	0
_old_int24	db	5 dup (0)
_link_state	db	16 dup (0)
_give_flag	db	-1
_give_pending	db	-1
_give_id	dw	-1
_give_amount	dd	0
_clock_minutes	dw	0
_clock_hours	db	12
_clock_day	db	3 dup (0)
_mouse_centre	db	33 dup (0)
	db	5
_soft_uses	db	3 dup (0)
_flag_4BF1	db	2 dup (0)
_last_item	db	-1
_cur_soft	db	-1
_cur_soft_level	db	-1, 4Ch
_deck_has	db	5 dup (0)
_ice_4bfc	db	0
_cyber_direct	db	0
_text_num	db	0
_text_flag	db	0
_text_sel	db	0, 0, 0, 0, -1, -1
_rec_state	dw	-1, -1, -1, -1, 0
_clock_flag	db	0, 0, 0, 0, 0, 0, 0, 1, 0
_toggle_flag	db	2 dup (0)
_player_dead	dw	2 dup (0)
_flag_4C1F	db	2 dup (0)
_names_bonus	dw	0
_flag_4C23	db	2 dup (0)
_have_text	dw	0
_flag_4C27	db	2 dup (0)
_flag_4C29	db	2 dup (0)
_trade_flag	dw	0
_flag_4C2D	db	2 dup (0)
_trade_total	dw	1000
_trade_paid	dw	0
_trade_stock	ORIGINAL
_rec_flag	db	-1
_clock_counter	dw	0
_msg_flag2	db	0
_menu_pick	db	0
_tries	db	0
_rank	db	3 dup (0)
_bank_due	dw	2 dup (0)
_search_rank	db	-1
_bonus_given	db	0
_msg_flag1	db	0
_acct1	dd	500000
_acct0	dd	30000
_trade_held	db	8 dup (0)
_cyber_var2	dw	0
_flag_4C59	db	0
_flag_4C5A	db	2 dup (0)
_clock_event	db	-1, 0, 0
_ice_beaten	db	10 dup (0)
_msg_flag0	db	2 dup (0)
_health_drain	db	9 dup (0)
_target_mode	db	0
_cyber_auto	db	3 dup (0)
_drain_timer	dd	6
_say_tbl	dw	3 dup (0)
_site_result	dw	0
_upgrade_bits	db	3 dup (0)
_health_max	LABEL	WORD
_upgrade_total	dw	2000
_bank_balance	dd	2000
_bank_log_pos	db	0
_xfer_total	dd	0
	dw	OFFSET _room_tbl
_alt_text	ORIGINAL
_health	dw	2000
_next_room	dw	0
_player_x	dw	160
_player_y	dw	105
_link_mode	dw	0
_bank_log	ORIGINAL
_no_tail	dw	0
_clock_stopped	dw	0
_menu_lock	dw	0
_link_sel	dw	0
_cyber_x	dw	0
_use_kind	db	0
_use_class	db	0
_panel_flag	db	0
_cyber_hold	db	0
_win_layer	dw	2
_save_end	db	0
_mouse_present	dw	0
_video_mode	dw	0
_cyber_no_draw	dw	0
_setup_col	dw	0
_setup_row	dw	0
_setup_rows	dw	2, 5, 2
_setup_opts0	dw	OFFSET _setup_str0, OFFSET _setup_str1, 0
_setup_opts1	dw	OFFSET _setup_str2, OFFSET _setup_str3, OFFSET _setup_str4
	dw	OFFSET _setup_str5, OFFSET _setup_str6, 0
_setup_opts2	dw	OFFSET _setup_str7, OFFSET _setup_str8, 0

_DATA	ENDS

END
