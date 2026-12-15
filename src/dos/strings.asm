; The game's string constants (DS:502A-6517), after the C library's _DATA:
; the compiler's CONST, in link order.  Hand-written as data (MASM 5.0),
; spliced by tools/scripts/gen_blob_asm.py; names are provisional.
;
; Game text is "name ORIGINAL": the build reads it from
; src/dos/content/strings.inc (never committed).  Format strings with no
; wording of their own (conversions, punctuation, file-name patterns) are
; written out, each padded to an even address as MSC laid them out.  An object runs to the next label, so
; strings that nothing names directly ride along with the one before them.
; The words named segof_x are the segment words (MSC's $T) through which
; the code reaches far objects.

	TITLE	strings.asm
	NAME	STRINGS

TEXTBUF_DATA	SEGMENT  PARA PUBLIC 'FAR_DATA'
EXTRN	_text_head:BYTE
EXTRN	_text_buf:BYTE
TEXTBUF_DATA	ENDS
FRAME_DATA	SEGMENT  PARA PUBLIC 'FAR_DATA'
EXTRN	_setup_attrs:BYTE
FRAME_DATA	ENDS
SCREEN_DATA	SEGMENT  PARA PUBLIC 'FAR_DATA'
EXTRN	_cyber_pix:BYTE
SCREEN_DATA	ENDS
DGROUP	GROUP	CONST
CONST	SEGMENT  WORD PUBLIC 'CONST'

_drv_cga	ORIGINAL
_drv_comp	ORIGINAL
_drv_ega	ORIGINAL
_drv_vga	ORIGINAL
_drv_tandy	ORIGINAL
_cfg_name	ORIGINAL
_res_cursor	ORIGINAL
_res_screen	ORIGINAL
_res_tails	ORIGINAL
_res_frame	ORIGINAL
_msg_new	ORIGINAL
_msg_name	ORIGINAL
_res_room_screen	ORIGINAL
_msg_bad_op	ORIGINAL
_msg_room_end	ORIGINAL
_msg_bad_script	ORIGINAL
_msg_level_try	ORIGINAL
_msg_level_ok	ORIGINAL
_msg_level_fail	ORIGINAL
_fmt_amount	db	'%ld', 0
_fmt_price	db	'%5u', 0
_fmt_cost	db	'%d', 0
	db	0		; pad to even
_msg_bad_site	ORIGINAL
_msg_search_date	ORIGINAL
_msg_search_body	ORIGINAL
_msg_search_ask0	ORIGINAL
_msg_search_ask1	ORIGINAL
_msg_trade	ORIGINAL
_fmt_trade_n	db	'%d', 0
	db	0		; pad to even
_fmt_trade_price	db	'%d', 0
	db	0		; pad to even
_fmt_settle_total	db	'%5d', 0
_fmt_settle_paid	db	' %5d ', 0
_fmt_settle_due	db	'%5d', 0
_fmt_bank_cash	db	'%ld', 0
_fmt_bank_saved	db	'%ld', 0
_fmt_res_name	db	'psycho%d.bih', 0
	db	0		; pad to even
_msg_list_a	ORIGINAL
_msg_list_b	ORIGINAL
_msg_list_exit	ORIGINAL
_msg_list_more	ORIGINAL
_fmt_inv_line	db	'%c%-15s%2d.0', 0
	db	0		; pad to even
_fmt_inv_item	db	'%c%s', 0
	db	0		; pad to even
_res_file1	ORIGINAL
_res_file2	ORIGINAL
_res_name_a	ORIGINAL
_res_name_b	ORIGINAL
_fmt_room_res	db	'r%d.bih', 0
_fmt_pic_res	db	'r%d.pic', 0
_fmt_anim_res	db	'r%d.anh', 0
_msg_opt0	ORIGINAL
_msg_opt1	ORIGINAL
_msg_opt2	ORIGINAL
_msg_opt3	ORIGINAL
_msg_opt4	ORIGINAL
_msg_opt5	ORIGINAL
_msg_opt6	ORIGINAL
_msg_opt7	ORIGINAL
_msg_opt8	ORIGINAL
_msg_opt9	ORIGINAL
_msg_save0	ORIGINAL
_msg_save1	ORIGINAL
_msg_save2	ORIGINAL
_msg_load0	ORIGINAL
_msg_load1	ORIGINAL
_msg_load2	ORIGINAL
_save_name	ORIGINAL
_msg_save_err	ORIGINAL
_load_name	ORIGINAL
segof__text_head	dw	SEG _text_head
_fmt_no_res	ORIGINAL
_fmt_path1	db	'%c:neuro%d.dat', 0
_fmt_path2	db	'%c:neuro%d.dat', 0
_msg_disk0	ORIGINAL
_msg_disk1	ORIGINAL
_msg_disk2	ORIGINAL
_msg_disk3	ORIGINAL
_walk_geom_res	ORIGINAL
_walk_anim_res	ORIGINAL
_frame_left	ORIGINAL
_frame_right	ORIGINAL
_bad_window_msg	ORIGINAL
_options_title	ORIGINAL
_check_res	ORIGINAL
_check_prompt	ORIGINAL
_check_ask	ORIGINAL
_check_wait	ORIGINAL
_check_wrong	ORIGINAL
_check_right	ORIGINAL
_info_res	ORIGINAL
_bank_title	ORIGINAL
_bank_heading	ORIGINAL
_bank_fmt1	db	'%ld', 0
_bank_fmt2	db	'%ld', 0
_bank_ask	ORIGINAL
_history_title	ORIGINAL
_history_kind0	ORIGINAL
_history_kind1	ORIGINAL
_history_kind2	ORIGINAL
_history_kind3	ORIGINAL
_history_fmt	db	'%s %-10s %8ld', 0
_date_fmt	db	'%02d/%02d/%02d', 0
	db	0		; pad to even
_browse_res	ORIGINAL
_browse_title	ORIGINAL
_browse_fmt	db	'%s %s', 0
_list_fmt0	db	'%d. %8s %s', 0
	db	0		; pad to even
_list_fmt1	db	'%d. %8s %-12s %-13s', 0
_list_more0	ORIGINAL
_list_more1	ORIGINAL
_database_title	ORIGINAL
_others_res	ORIGINAL
_others_title	ORIGINAL
_names_title	ORIGINAL
_names_prompt	ORIGINAL
_names_key1	ORIGINAL
_names_key2	ORIGINAL
_inv_actions	ORIGINAL
_inv_give	ORIGINAL
_inv_erase	ORIGINAL
_inv_operate	ORIGINAL
_inv_discard	ORIGINAL
_inv_sure	ORIGINAL
_pick_title0	ORIGINAL
_pick_title1	ORIGINAL
_pick_cash_fmt	ORIGINAL
_pick_fmt0	db	'%d. %c%s', 0
	db	0		; pad to even
_pick_fmt1	db	'%d. %c%-11s %2d.0', 0
_pick_exit	ORIGINAL
_pick_more	ORIGINAL
_pick_none0	ORIGINAL
_pick_none1	ORIGINAL
_pick_none	ORIGINAL
_cash_name_fmt	ORIGINAL
_sure_fmt0	db	'%s %d.0', 0
_sure_fmt1	db	'%s', 0
	db	0		; pad to even
_sure_prompt	ORIGINAL
_give_cash_title	ORIGINAL
_give_cash_fmt	ORIGINAL
_give_title	ORIGINAL
_shop_title	ORIGINAL
_shop_more	ORIGINAL
_shop_exit	ORIGINAL
_stock_fmt0	db	'%d. %-13s %d.0 %6ld', 0
_stock_fmt1	db	'%d. %-18s %2d %6ld', 0
	db	0		; pad to even
_buy_title	ORIGINAL
_buy_more	ORIGINAL
_buy_exit	ORIGINAL
_sell_title	ORIGINAL
_sell_more	ORIGINAL
_sell_exit	ORIGINAL
_upgrade_blank	ORIGINAL
_upgrade_fmt	db	'%27s', 0
	db	0		; pad to even
_upgrade_price_fmt	db	'%-5d', 0
	db	0		; pad to even
_cash_fmt	db	'%-8ld', 0
_level_title	ORIGINAL
_level_more	ORIGINAL
_level_exit	ORIGINAL
_level_fmt	db	'%d. %s', 0
	db	0		; pad to even
_level_price_fmt	db	'%d', 0
	db	0		; pad to even
_soft_title	ORIGINAL
_soft_none	ORIGINAL
_soft_more	ORIGINAL
_soft_exit	ORIGINAL
_soft_bad_title	ORIGINAL
_soft_bad	ORIGINAL
_soft_blank	ORIGINAL
_soft_line_fmt	db	'%24s', 0
	db	0		; pad to even
_soft_level_fmt	db	'%2d', 0
_thing_msg0	ORIGINAL
_thing_msg1	ORIGINAL
_thing_msg2	ORIGINAL
_thing_msg3	ORIGINAL
_thing_msg4	ORIGINAL
_thing_msg5	ORIGINAL
_thing_msg6	ORIGINAL
_thing_msg7	ORIGINAL
_thing_msg8	ORIGINAL
_thing_msg9	ORIGINAL
_thing_msg10	ORIGINAL
_thing_title	ORIGINAL
_soft_wait_msg	ORIGINAL
_s3_title	ORIGINAL
_s3_none	ORIGINAL
_s3_done	ORIGINAL
_s3_fail	ORIGINAL
_s4_title	ORIGINAL
_s4_none	ORIGINAL
_s4_done	ORIGINAL
_s4_fail	ORIGINAL
_s4_wrong	ORIGINAL
_s7_word0	ORIGINAL
_s7_word1	ORIGINAL
_s7_word2	ORIGINAL
_s7_word3	ORIGINAL
_s7_word4	ORIGINAL
_s7_word5	ORIGINAL
_s7_word6	ORIGINAL
_s7_word7	ORIGINAL
_s7_word8	ORIGINAL
_s7_word9	ORIGINAL
_s7_word10	ORIGINAL
_s7_word11	ORIGINAL
_s7_word12	ORIGINAL
_s7_word13	ORIGINAL
_s7_word14	ORIGINAL
_s7_word15	ORIGINAL
_s7_word16	ORIGINAL
_s7_word17	ORIGINAL
_s7_word18	ORIGINAL
_s7_word19	ORIGINAL
_s7_answer0	ORIGINAL
_s7_answer1	ORIGINAL
_s7_answer2	ORIGINAL
_s7_answer3	ORIGINAL
_s7_answer4	ORIGINAL
_s7_answer5	ORIGINAL
_s7_answer6	ORIGINAL
_s7_answer7	ORIGINAL
_s7_answer8	ORIGINAL
_s7_answer9	ORIGINAL
_s7_answer10	ORIGINAL
_s7_answer11	ORIGINAL
_s7_answer12	ORIGINAL
_s7_answer13	ORIGINAL
_s7_answer14	ORIGINAL
_s7_answer15	ORIGINAL
_s7_answer16	ORIGINAL
_s7_answer17	ORIGINAL
_s7_answer18	ORIGINAL
_s7_answer19	ORIGINAL
_s7_title	ORIGINAL
_s7_prompt	ORIGINAL
_s7_ok	ORIGINAL
_s7_unknown	ORIGINAL
_text_res_fmt	db	'romcon%d.txh', 0
	db	0		; pad to even
segof__text_buf	dw	SEG _text_buf
_text_title	ORIGINAL
_text_on	ORIGINAL
_text_off	ORIGINAL
_text_res_fmt2	db	'romcon%d.txh', 0
	db	0		; pad to even
segof_5DE6	dw	SEG _text_buf
_s15_line1	ORIGINAL
_s15_line2	ORIGINAL
_s15_line3	ORIGINAL
_s15_line4	ORIGINAL
_s15_line5	ORIGINAL
_link_title	ORIGINAL
_link_prompt	ORIGINAL
_link_unknown	ORIGINAL
_link_too_low	ORIGINAL
_link_res_fmt	db	'db%d.bih', 0
	db	0		; pad to even
_script_more	ORIGINAL
_script_end_title	ORIGINAL
_script_end	ORIGINAL
_drain_fmt	ORIGINAL
_thing_fmt	db	'%c%-11s %d.0', 0
	db	0		; pad to even
_pw_title	ORIGINAL
_pw_bad1	ORIGINAL
_pw_bad2	ORIGINAL
_pw_ok	ORIGINAL
_drain_fmt2	db	'%8ld', 0
	db	0		; pad to even
_s8_wait	ORIGINAL
_s8_none	ORIGINAL
_s8_full	ORIGINAL
_s8_ok	ORIGINAL
_s8_blank	ORIGINAL
_world_res	ORIGINAL
_rec_exit	ORIGINAL
_rec_more	ORIGINAL
_rec_head	ORIGINAL
_rec_line_fmt	db	'%d. %s', 0
	db	0		; pad to even
_rec_exit2	ORIGINAL
_rec_edit	ORIGINAL
_rec_label	ORIGINAL
_rec_info_fmt	db	'%s %s', 0
_rec_fmt1	db	'%-18s', 0
_rec_fmt2	db	'%-9s', 0
	db	0		; pad to even
_rec_key1	ORIGINAL
_rec_key2	ORIGINAL
_rec_key3	ORIGINAL
_msg_exit	ORIGINAL
_msg_more	ORIGINAL
_msg_head1	ORIGINAL
_msg_head2	ORIGINAL
_msg_fatal	ORIGINAL
_msg_fmt1	db	'%s', 0
	db	0		; pad to even
_msg_fmt2	db	'%s', 0
	db	0		; pad to even
_msg_fmt3	db	'%s', 0
	db	0		; pad to even
_num_fmt	db	'%d.', 0
_pw_show_title	ORIGINAL
_pos_x_fmt	db	'%3d', 0
_pos_y_fmt	db	'%3d', 0
_zone_fmt	db	'%d', 0
	db	0		; pad to even
_cyber_res1	ORIGINAL
_cyber_res2	ORIGINAL
_cyber_res3	ORIGINAL
_cyber_res4	ORIGINAL
_site_res	ORIGINAL
_ice_ask	ORIGINAL
_ice_res	ORIGINAL
_ice_fmt	db	'aip%d.imh', 0
_ice_res1	ORIGINAL
_ice_res2	ORIGINAL
_ice_res3	ORIGINAL
_ice_res4	ORIGINAL
_ice_miss	ORIGINAL
_ice_res5	ORIGINAL
_ice_ask_t	ORIGINAL
_ice_ask_f	db	'%s %d.0', 0
_ice_ask_q	ORIGINAL
_ice_6_msg	ORIGINAL
segof__cyber_pix	dw	SEG _cyber_pix
_ice_c116_t	ORIGINAL
_ice_c116_f	ORIGINAL
_ice_res6	ORIGINAL
_ice_res7	ORIGINAL
_ice_res8	ORIGINAL
_ice_res9	ORIGINAL
_ice_c633_m	ORIGINAL
_ice_c6dd_m	ORIGINAL
_ice_an_t	ORIGINAL
_ice_an_f1	db	'%u', 0
	db	0		; pad to even
_ice_an_t2	ORIGINAL
_ice_an_f2	db	'%u', 0
	db	0		; pad to even
_ice_an_t3	ORIGINAL
_ice_an_t4	ORIGINAL
_ice_an_f4	db	'%u', 0
	db	0		; pad to even
_ice_c9cf_m1	ORIGINAL
_ice_c9cf_m2	ORIGINAL
_ice_caf2_m1	ORIGINAL
_ice_caf2_m2	ORIGINAL
_ice_cbe3_m	ORIGINAL
_ice_cbe3_f	ORIGINAL
_tm_fmt0	db	'$%7ld', 0
_tm_fmt1	db	'%8d', 0
_tm_fmt2	db	'   %02d:%02d', 0
	db	0		; pad to even
_setup_str0	ORIGINAL
_setup_str1	ORIGINAL
_setup_str2	ORIGINAL
_setup_str3	ORIGINAL
_setup_str4	ORIGINAL
_setup_str5	ORIGINAL
_setup_str6	ORIGINAL
_setup_str7	ORIGINAL
_setup_str8	ORIGINAL
_setup_msg0	ORIGINAL
_setup_msg1	ORIGINAL
_setup_cfg	ORIGINAL
_setup_msg2	ORIGINAL
_setup_title0	ORIGINAL
_setup_title1	ORIGINAL
_setup_title2	ORIGINAL
_setup_head0	ORIGINAL
_setup_head1	ORIGINAL
_setup_head2	ORIGINAL
_setup_help0	ORIGINAL
_setup_help1	ORIGINAL
_setup_help2	ORIGINAL
_setup_help3	ORIGINAL
segof__setup_attrs	dw	SEG _setup_attrs

CONST	ENDS

END
