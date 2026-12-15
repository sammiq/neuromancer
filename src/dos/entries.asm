; SEG_1069: the two lists of dated entries shown by the options screens
; (browse_entries in options.c).  Hand-written as data (MASM 5.0), spliced
; by tools/scripts/gen_blob_asm.py; names are provisional.
;
; struct entry (40 bytes): a near pointer to a game variable (0: always
; shown), the value it is tested against, flags (80h: dated; low 4 bits:
; kind, 3 ends a list), then the name, text and second text.  All but the
; pointer is game content: "ORIGINAL 38" reads those bytes from
; src/dos/content/entries.inc (never committed).

	TITLE	entries.asm
	NAME	ENTRIES

_DATA	SEGMENT  WORD PUBLIC 'DATA'
EXTRN	_clock_day:BYTE
EXTRN	_flag_4BF1:BYTE
EXTRN	_flag_4C1F:BYTE
EXTRN	_flag_4C23:BYTE
EXTRN	_flag_4C27:BYTE
EXTRN	_flag_4C29:BYTE
EXTRN	_flag_4C2D:BYTE
EXTRN	_flag_4C59:BYTE
EXTRN	_flag_4C5A:BYTE
EXTRN	_have_text:WORD
EXTRN	_names_bonus:WORD
EXTRN	_trade_flag:WORD
_DATA	ENDS
DGROUP	GROUP	_DATA

ENTRIES_DATA	SEGMENT  PARA PUBLIC 'FAR_DATA'
_entries	LABEL	BYTE
	dw	0			; 0
	ORIGINAL 38
	dw	0			; 1
	ORIGINAL 38
	dw	0			; 2
	ORIGINAL 38
	dw	OFFSET _clock_day	; 3
	ORIGINAL 38
	dw	OFFSET _clock_day	; 4
	ORIGINAL 38
	dw	OFFSET _clock_day	; 5
	ORIGINAL 38
	dw	OFFSET _clock_day	; 6
	ORIGINAL 38
	dw	OFFSET _clock_day	; 7
	ORIGINAL 38
	dw	OFFSET _clock_day	; 8
	ORIGINAL 38
	dw	OFFSET _clock_day	; 9
	ORIGINAL 38
	dw	OFFSET _clock_day	; 10
	ORIGINAL 38
	dw	OFFSET _flag_4C1F	; 11
	ORIGINAL 38
	dw	OFFSET _flag_4C59	; 12
	ORIGINAL 38
	dw	OFFSET _flag_4C5A	; 13
	ORIGINAL 38
	dw	OFFSET _flag_4C23	; 14
	ORIGINAL 38
	dw	OFFSET _flag_4C27	; 15
	ORIGINAL 38
	dw	OFFSET _flag_4C29	; 16
	ORIGINAL 38
	dw	OFFSET _have_text	; 17
	ORIGINAL 38
	dw	OFFSET _trade_flag	; 18
	ORIGINAL 38
	dw	OFFSET _flag_4C2D	; 19
	ORIGINAL 38
	dw	0			; 20
	ORIGINAL 38
; the second list, kind 1 (entries + 21)
	dw	0			; 21
	ORIGINAL 38
	dw	0			; 22
	ORIGINAL 38
	dw	0			; 23
	ORIGINAL 38
	dw	0			; 24
	ORIGINAL 38
	dw	0			; 25
	ORIGINAL 38
	dw	0			; 26
	ORIGINAL 38
	dw	0			; 27
	ORIGINAL 38
	dw	0			; 28
	ORIGINAL 38
	dw	0			; 29
	ORIGINAL 38
	dw	0			; 30
	ORIGINAL 38
	dw	0			; 31
	ORIGINAL 38
	dw	0			; 32
	ORIGINAL 38
	dw	OFFSET _clock_day	; 33
	ORIGINAL 38
	dw	OFFSET _clock_day	; 34
	ORIGINAL 38
	dw	OFFSET _clock_day	; 35
	ORIGINAL 38
	dw	OFFSET _clock_day	; 36
	ORIGINAL 38
	dw	OFFSET _clock_day	; 37
	ORIGINAL 38
	dw	OFFSET _clock_day	; 38
	ORIGINAL 38
	dw	OFFSET _flag_4BF1	; 39
	ORIGINAL 38
	dw	OFFSET _names_bonus	; 40
	ORIGINAL 38
	dw	OFFSET _have_text	; 41
	ORIGINAL 38
	dw	0			; 42
	ORIGINAL 38
	db	8 dup (0)
ENTRIES_DATA	ENDS

END
