; The PC speaker music driver: SEG_1037, with its data in SEG_16F2.
; Hand-written assembly (MASM 5.0), far code.  Names are provisional.
;
; Four voices of 30h bytes each (from snd_voice), of which the first one
; sounding plays.  Word 0 of a voice counts down the current note, word 2
; points into its sequence; the rest hold pitch, slides, vibrato and the
; envelope list.

	TITLE	sound.asm
	NAME	SOUND

SOUND_TEXT	SEGMENT  BYTE PUBLIC 'CODE'
SOUND_TEXT	ENDS
SOUND_DATA	SEGMENT  PARA PUBLIC 'FAR_DATA'
EXTRN	_snd_busy:BYTE
EXTRN	_snd_count:BYTE
EXTRN	_snd_cur:WORD
EXTRN	_snd_freqs:WORD
EXTRN	_snd_lengths:BYTE
EXTRN	_snd_notes:WORD
EXTRN	_snd_ops:WORD
EXTRN	_snd_ret:WORD
EXTRN	_snd_song:WORD
EXTRN	_snd_songs:WORD
EXTRN	_snd_speaker:WORD
EXTRN	_snd_tick:BYTE
EXTRN	_snd_voice:BYTE
EXTRN	_snd_voices:WORD
EXTRN	_snd_vsize:BYTE
SOUND_DATA	ENDS
	ASSUME  CS: SOUND_TEXT, DS: SOUND_DATA

SOUND_TEXT	SEGMENT

; The old timer handler (the segment is placed 6 bytes into its paragraph).
	PUBLIC	_old_int8
_old_int8	dd	0
; sound_init(): take over the timer interrupt (int 8) at 18.2 * 13 Hz,
; chaining to the old handler every 13th tick.
	PUBLIC	_sound_init
_sound_init	PROC FAR
	push	ds
	push	es
	mov	ax,SEG _snd_tick
	mov	ds,ax
	mov	ax,3508h
	int	21h
	mov	WORD PTR cs:_old_int8,bx
	mov	WORD PTR cs:_old_int8+2,es
	push	ds
	mov	dx,SEG _snd_int8
	mov	ds,dx
	mov	dx,OFFSET _snd_int8
	mov	ax,2508h
	int	21h
	pop	ds
	mov	al,0B6h
	out	43h,al
	mov	ax,13B1h
	out	40h,al
	mov	al,ah
	out	40h,al
	pop	es
	pop	ds
	retf
_sound_init	ENDP

; sound_stop(): restore the timer and silence the speaker.
	PUBLIC	_sound_stop
_sound_stop	PROC FAR
	push	ds
	mov	ax,SEG _snd_tick
	mov	ds,ax
	mov	ax,0FFFFh
	out	40h,al
	mov	al,ah
	out	40h,al
	push	ds
	mov	dx,WORD PTR cs:_old_int8
	mov	ax,WORD PTR cs:_old_int8+2
	mov	ds,ax
	mov	ax,2508h
	int	21h
	pop	ds
	in	al,61h
	and	al,0FCh
	out	61h,al
	pop	ds
	retf
_sound_stop	ENDP

; The timer interrupt.
	PUBLIC	_snd_int8
_snd_int8	PROC FAR
	sti
	push	ax
	push	bx
	push	dx
	push	ds
	push	si
	mov	ax,SEG _snd_tick
	mov	ds,ax
	cmp	BYTE PTR _snd_busy,0
	jne	int8_busy
	mov	BYTE PTR _snd_busy,1
	call	_snd_update
	mov	BYTE PTR _snd_busy,0
int8_busy:
	dec	BYTE PTR _snd_tick
	jne	int8_ack
	mov	BYTE PTR _snd_tick,0Dh
	pop	si
	pop	ds
	pop	dx
	pop	bx
	pop	ax
	jmp	DWORD PTR cs:_old_int8
int8_ack:
	mov	al,20h
	out	20h,al
	pop	si
	pop	ds
	pop	dx
	pop	bx
	pop	ax
	iret
_snd_int8	ENDP

; Each tick: step the four voices; the first one sounding drives the
; speaker (timer 2).
	PUBLIC	_snd_update
_snd_update	PROC NEAR
	mov	bx,WORD PTR _snd_song
	cmp	bx,0
	je	speaker
	mov	WORD PTR _snd_speaker,0
	mov	BYTE PTR _snd_count,4
	mov	si,OFFSET _snd_freqs
	mov	WORD PTR _snd_notes,si
	mov	si,OFFSET _snd_voice
	mov	WORD PTR _snd_voices,si
next_voice:
	cmp	WORD PTR [si],0
	je	voice_done
	call	_voice_step
	cmp	WORD PTR _snd_speaker,0
	jne	voice_done
	cmp	WORD PTR [si+0Ah],0
	je	voice_done
	cmp	WORD PTR [si],0
	je	voice_done
	mov	WORD PTR _snd_speaker,si
voice_done:
	add	si,30h
	dec	BYTE PTR _snd_count
	jne	next_voice
	mov	bx,WORD PTR _snd_speaker
	cmp	bx,0
	je	speaker
	mov	si,bx
	mov	ax,WORD PTR [si+8]
	out	42h,al
	mov	al,ah
	out	42h,al
	mov	bx,WORD PTR [si+0Ah]
	and	bl,3
speaker:
	in	al,61h
	and	al,0FCh
	or	al,bl
	out	61h,al
	ret
_snd_update	ENDP

; Step voice si: pitch slides, vibrato from a wave table, the envelope
; list, and the sequence when its note runs out.
	PUBLIC	_voice_step
_voice_step	PROC NEAR
	push	cx
	push	di
	mov	ax,WORD PTR [si+0Ch]
	add	WORD PTR [si+0Ah],ax
	mov	ax,WORD PTR [si+6]
	add	WORD PTR [si+4],ax
	sub	dx,dx
	mov	ax,WORD PTR [si+1Eh]
	add	ax,WORD PTR [si+20h]
	je	no_wave
	cmp	ax,WORD PTR [si+24h]
	jb	wave_wrap
	sub	ax,WORD PTR [si+24h]
wave_wrap:
	mov	WORD PTR [si+1Eh],ax
	mov	cl,4
	sar	ax,cl
	add	ax,WORD PTR [si+1Ch]
	mov	di,ax
	mov	ah,BYTE PTR [di]
	mov	al,0
	imul	WORD PTR [si+22h]
no_wave:
	add	dx,WORD PTR [si+4]
	mov	WORD PTR [si+8],dx
	cmp	WORD PTR [si+14h],0
	je	no_release
	dec	WORD PTR [si+14h]
	jne	no_release
	mov	WORD PTR [si+18h],10h
	mov	WORD PTR [si+1Ah],1
no_release:
	dec	WORD PTR [si]
	jne	envelope
	call	_seq_run
envelope:
	cmp	WORD PTR [si+1Ah],0
	je	step_done
	dec	WORD PTR [si+1Ah]
	jne	step_done
env_entry:
	mov	bx,WORD PTR [si+16h]
	add	bx,WORD PTR [si+18h]
	cmp	WORD PTR [bx+2],0FFFFh
	jne	env_step
	mov	ax,WORD PTR [bx]
	mov	WORD PTR [si+0Ah],ax
	cmp	ax,0
	jne	env_hold
	mov	WORD PTR [si+0Ch],ax
env_hold:
	add	WORD PTR [si+18h],4
	jmp	env_entry
env_step:
	mov	ax,WORD PTR [bx]
	mov	WORD PTR [si+0Ch],ax
	mov	ax,WORD PTR [bx+2]
	mov	WORD PTR [si+1Ah],ax
	add	WORD PTR [si+18h],4
step_done:
	pop	di
	pop	cx
	ret
_voice_step	ENDP

; Run voice si's sequence up to its next note.  Bytes FA-FF are the
; opcodes below; others are notes: the top 3 bits pick the voice, the
; low 5 a length; the next byte the pitch (7Fh a rest), bit 7 of the
; byte after that: another note follows at the same time.
	PUBLIC	_seq_run
_seq_run	PROC NEAR
	mov	di,WORD PTR [si+2]
	cmp	di,0
	jne	seq_go
	ret
seq_go:
	mov	WORD PTR _snd_cur,si
seq_next:
	mov	bl,BYTE PTR [di]
	inc	di
	cmp	bl,0FAh
	jae	seq_op
	jmp	note
seq_op:
	sub	bh,bh
	sub	bl,0FAh
	add	bl,bl
	jmp	WORD PTR _snd_ops[bx]
; FE n target: loop to target until voice word n runs out
	PUBLIC	_op_loop
_op_loop	LABEL	NEAR
	mov	bl,BYTE PTR [di]
	inc	di
	mov	bh,0
	mov	ax,WORD PTR [di]
	add	di,2
	cmp	WORD PTR [bx+si],0
	je	loop_jump
	dec	WORD PTR [bx+si]
	je	seq_next
loop_jump:
	mov	di,ax
	jmp	seq_next
; FD v: make voice v (an offset) current, and reset it
	PUBLIC	_op_voice
_op_voice	LABEL	NEAR
	mov	si,WORD PTR [di]
	add	di,2
	add	si,WORD PTR _snd_voices
; FA: reset the current voice
	PUBLIC	_op_reset
_op_reset	LABEL	NEAR
	sub	bx,bx
	mov	WORD PTR [si+4],bx
	mov	WORD PTR [si+6],bx
	mov	WORD PTR [si+8],bx
	mov	WORD PTR [si+0Ah],bx
	mov	WORD PTR [si+0Ch],bx
	mov	WORD PTR [si+10h],bx
	mov	WORD PTR [si+12h],bx
	mov	WORD PTR [si+16h],bx
	mov	WORD PTR [si+18h],bx
	mov	WORD PTR [si+1Ah],bx
	mov	WORD PTR [si+1Ch],bx
	mov	WORD PTR [si+1Eh],bx
	mov	WORD PTR [si+20h],bx
	mov	WORD PTR [si+22h],bx
	mov	WORD PTR [si+24h],bx
	jmp	seq_next
; FF n w: set voice word n to w; n = 0 ends this step
	PUBLIC	_op_set
_op_set	LABEL	NEAR
	mov	bl,BYTE PTR [di]
	inc	di
	mov	bh,0
	mov	ax,WORD PTR [di]
	inc	di
	inc	di
	mov	WORD PTR [bx+si],ax
	cmp	bl,0
	jne	seq_next
seq_wait:
	mov	si,WORD PTR _snd_cur
	cmp	WORD PTR [si],0
	jne	seq_save
	mov	di,0
seq_save:
	mov	WORD PTR [si+2],di
	ret
; FB: return from a called sequence
	PUBLIC	_op_return
_op_return	LABEL	NEAR
	mov	di,WORD PTR _snd_ret
	jmp	seq_next
; FC addr: call the sequence at addr
	PUBLIC	_op_call
_op_call	LABEL	NEAR
	mov	ax,WORD PTR [di]
	add	di,2
	mov	WORD PTR _snd_ret,di
	mov	di,ax
	jmp	seq_next
note_next:
	mov	bl,BYTE PTR [di]
	inc	di
note:
	push	di
	mov	al,bl
	mov	cl,5
	shr	al,cl
	mul	BYTE PTR _snd_vsize
	add	ax,WORD PTR _snd_voices
	mov	di,ax
	and	bx,1Fh
	mov	ax,WORD PTR [si+0Eh]
	cmp	al,0
	jne	note_len
	inc	al
note_len:
	mul	BYTE PTR _snd_lengths[bx]
	mov	WORD PTR [si],ax
	pop	bx
	push	bx
	mov	al,BYTE PTR [bx]
	and	ax,7Fh
	cmp	ax,7Fh
	je	note_rest
	mov	cx,WORD PTR [si]
	mov	WORD PTR [di],cx
	sub	cx,WORD PTR [di+10h]
	mov	WORD PTR [di+14h],cx
	add	ax,WORD PTR [di+12h]
	mov	WORD PTR [di+18h],0
	mov	WORD PTR [di+1Ah],1
	mov	cx,0FFh
octave:
	inc	cl
	sub	ax,0Ch
	jae	octave
	add	ax,0Ch
	mov	bx,ax
	add	bx,bx
	add	bx,WORD PTR _snd_notes
	mov	ax,WORD PTR [bx]
	shr	ax,cl
	mov	WORD PTR [di+4],ax
	mov	WORD PTR [di+8],ax
note_rest:
	pop	di
	mov	al,BYTE PTR [di]
	inc	di
	and	al,80h
	je	note_end
	jmp	note_next
note_end:
	jmp	seq_wait
_seq_run	ENDP

; sound_play(int song): start song (0: silence) on its voices.
	PUBLIC	_sound_play
_sound_play	PROC FAR
	push	bp
	mov	bp,sp
	push	ax
	push	bx
	push	di
	push	si
	push	ds
	mov	si,SEG _snd_tick
	mov	ds,si
	mov	si,WORD PTR [bp+6]
	mov	WORD PTR _snd_song,si
	add	si,si
	add	si,si
	add	si,si
	mov	BYTE PTR _snd_busy,1
	mov	BYTE PTR _snd_count,4
	mov	di,OFFSET _snd_voice
play_voice:
	mov	ax,WORD PTR _snd_songs[si]
	cmp	ax,0
	je	play_next
	mov	bx,2Eh
play_clear:
	mov	WORD PTR [bx+di],0
	sub	bx,2
	jge	play_clear
	mov	WORD PTR [di+2],ax
	mov	WORD PTR [di],1
play_next:
	add	di,30h
	add	si,2
	dec	BYTE PTR _snd_count
	jne	play_voice
	mov	BYTE PTR _snd_busy,0
	pop	ds
	pop	si
	pop	di
	pop	bx
	pop	ax
	pop	bp
	retf
_sound_play	ENDP

SOUND_TEXT	ENDS
END
