; The far data segments that are buffers, filled at run time: pictures,
; sprites, the screen and window save areas, the video driver's space.
; Hand-written as data (MASM 5.0), spliced by tools/scripts/gen_blob_asm.py;
; names are provisional.  Each segment's first bytes before its first object
; are unused.  "name ORIGINAL" stands for game content: the build takes
; those bytes from the user's own NEURO.EXE, so none is kept in source.

	TITLE	fardata.asm
	NAME	FARDATA

TEXTBUF_DATA	SEGMENT  PARA PUBLIC 'FAR_DATA'
_text_buf	LABEL	BYTE		; text being laid out in a window
_text_head	db	0FFh		; FFh: empty
	db	1023 dup (0)
TEXTBUF_DATA	ENDS

FRAME_DATA	SEGMENT  PARA PUBLIC 'FAR_DATA'
_setup_attrs	ORIGINAL		; text attributes of the setup screen
_frame_buf	db	24012 dup (0)	; where the layers are composed
FRAME_DATA	ENDS

DRIVER_DATA	SEGMENT  PARA PUBLIC 'FAR_DATA'
	db	2 dup (0)
_drv_blob	db	1198 dup (0)	; the video driver is loaded here
DRIVER_DATA	ENDS

CURSOR_DATA	SEGMENT  PARA PUBLIC 'FAR_DATA'
	db	2 dup (0)
_cursor_sprite	db	398 dup (0)
CURSOR_DATA	ENDS

SCREEN_DATA	SEGMENT  PARA PUBLIC 'FAR_DATA'
	db	2 dup (0)
_full_screen	db	8 dup (0)	; sprite header for the whole screen
_cyber_pix	db	12800 dup (0)
_cyber_back	db	10408 dup (0)
_cyber_panel	db	8846 dup (0)
SCREEN_DATA	ENDS

WINBUF_DATA	SEGMENT  PARA PUBLIC 'FAR_DATA'
	db	2 dup (0)
_win_default_buf db	23048 dup (0)
_ice_win	db	6952 dup (0)
_text_save	db	11998 dup (0)
WINBUF_DATA	ENDS

PANEL_DATA	SEGMENT  PARA PUBLIC 'FAR_DATA'
	db	10 dup (0)
_panel_buf	db	8 dup (0)	; sprite header
_screen_save	db	5630 dup (0)
PANEL_DATA	ENDS

IMAGES_DATA	SEGMENT  PARA PUBLIC 'FAR_DATA'
	db	2 dup (0)
_walk_images	db	8808 dup (0)
_cyber_img1	db	8808 dup (0)
_cyber_img2	db	8808 dup (0)
_cyber_img3	db	8808 dup (0)
_cyber_img4	db	1768 dup (0)
_cyber_images	db	7040 dup (0)
_cyber_img5	db	17958 dup (0)
IMAGES_DATA	ENDS

TAILS_DATA	SEGMENT  PARA PUBLIC 'FAR_DATA'
	db	2 dup (0)
_think_tail_left db	110 dup (0)	; tails of speech and thought bubbles
_think_tail_right db	110 dup (0)
_say_tail_left	db	198 dup (0)
_say_tail_right	db	188 dup (0)
TAILS_DATA	ENDS

ROOM_DATA	SEGMENT  PARA PUBLIC 'FAR_DATA'
	db	10 dup (0)
_room_frame	dw	0, 0, 152, 112	; sprite header: width in bytes, height
_room_state	db	17038 dup (0)
ROOM_DATA	ENDS

ROOMGFX_DATA	SEGMENT  PARA PUBLIC 'FAR_DATA'
_room_geoms	db	1160 dup (0)
_anim_data	db	20000 dup (0)
_ice_gfx	db	2808 dup (0)
ROOMGFX_DATA	ENDS

END
