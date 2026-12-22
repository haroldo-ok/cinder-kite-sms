/* reel player: tile uploads paced for active display, name-table swaps in VBlank */
#include "SMSlib.h"
extern const unsigned char ttab[];
unsigned char *vp; volatile unsigned char vb,ticks;
unsigned char up_n;
void frame_isr(void){vb=1;ticks++;}
/* uploads tiles until the step is complete (returns 1) or the beam nears VBlank (returns 0) */
unsigned char vid_tiles(void) __naked {
__asm
	ld hl,(_vp)
vt_loop:
	ld a,(_vb)
	or a
	jr nz,vt_stop
	in a,(0x7e)
	sub a,#184
	cp a,#8
	jr c,vt_stop
	ld a,(hl)
	inc hl
	or a
	jr z,vt_done
	cp a,#0xff
	jp nz,vt_op
	ld a,(0xffff)
	inc a
	ld (0xffff),a
	ld hl,#0x8000
	jr vt_loop
vt_stop:
	ld (_vp),hl
	xor a,a
	ret
vt_done:
	ld (_vp),hl
	ld a,#1
	ret
vt_op:
	bit 7,a
	jp nz,vt_two
	ld d,a
	ld a,(hl)
	inc hl
	di
	out (0xbf),a
	ld a,d
	out (0xbf),a
	ei
	ld c,#0xbe
	.rept 32
	outi
	nop
	nop
	nop
	.endm
	jp vt_loop
vt_two:
	and a,#0x3f
	or a,#0x40
	ld d,a
	ld a,(hl)
	inc hl
	di
	out (0xbf),a
	ld a,d
	out (0xbf),a
	ei
	ld c,(hl)
	inc hl
	ld b,(hl)
	inc hl
	push hl
	ld hl,#_ttab
	add hl,bc
	ld b,(hl)
	inc hl
	ld c,(hl)
	inc hl
	ld d,(hl)
	inc hl
	ld e,(hl)
	inc hl
	push hl
	exx
	pop hl
	ld b,(hl)
	inc hl
	ld c,(hl)
	inc hl
	ld d,(hl)
	inc hl
	ld e,(hl)
	exx
	pop hl
	.rept 8
	ld a,(hl)
	inc hl
	.db 0xfd,0x6f
	and a,b
	xor a,c
	out (0xbe),a
	.db 0xfd,0x7d
	and a,d
	xor a,e
	out (0xbe),a
	exx
	.db 0xfd,0x7d
	and a,b
	xor a,c
	out (0xbe),a
	.db 0xfd,0x7d
	and a,d
	xor a,e
	out (0xbe),a
	exx
	.endm
	jp vt_loop
__endasm;}
/* one chunk of name-table runs. call only at the top of VBlank */
void vid_cells(void) __naked {
__asm
	ld hl,(_vp)
vc_run:
	ld a,(hl)
	inc hl
	or a,a
	jp z,vc_end
	ld b,a
	ld c,#0xbf
	outi
	outi
	ld c,#0xbe
	bit 7,a
	jp nz,vc_rep
	add a,a
	add a,a
	ld e,a
	ld d,#0
	push hl
	ld hl,#vc_oend
	or a,a
	sbc hl,de
	ex (sp),hl
	ret
	.rept 64
	outi
	.endm
vc_oend:
	jp vc_run
vc_rep:
	and a,#0x7f
	ld b,a
	ld e,(hl)
	inc hl
	ld d,(hl)
	inc hl
vc_rl:
	ld a,e
	out (0xbe),a
	ld a,d
	out (0xbe),a
	djnz vc_rl
	jp vc_run
vc_end:
	ld (_vp),hl
	ret
__endasm;}
/* fast sprite pattern upload, up_n blocks of 64 bytes (one 8x16 sprite each), VBlank only */
void fast_up(const void *src,unsigned int dst) __naked __sdcccall(1) {
	src;dst;
__asm
	ld c,#0xbf
	out (c),e
	ld a,d
	or a,#0x40
	out (c),a
	ld c,#0xbe
	ld a,(_up_n)
fu_l:
	.rept 64
	outi
	.endm
	dec a
	jp nz,fu_l
	ret
__endasm;}

extern const unsigned char scale[];extern const unsigned int qsq[];
/* v * scale[z] / 128 rounded, by quarter squares */
int proj(signed char v,unsigned char z) __naked __sdcccall(1) {
	v;z;
__asm
	ld c,a
	or a,a
	jp p,pj_p
	neg
pj_p:
	ld b,a
	ld h,#0
	ld de,#_scale
	add hl,de
	ld a,(hl)
	ld e,a
	add a,b
	ld l,a
	ld a,#0
	adc a,a
	ld h,a
	ld a,b
	sub a,e
	jr nc,pj_q
	neg
pj_q:
	add hl,hl
	ld de,#_qsq
	add hl,de
	ld e,(hl)
	inc hl
	ld d,(hl)
	push de
	ld l,a
	ld h,#0
	add hl,hl
	ld de,#_qsq
	add hl,de
	ld e,(hl)
	inc hl
	ld d,(hl)
	pop hl
	or a,a
	sbc hl,de
	add hl,hl
	ld a,l
	add a,a
	ld a,h
	adc a,#0
	ld e,a
	ld d,#0
	bit 7,c
	ret z
	xor a,a
	sub a,e
	ld e,a
	sbc a,a
	ld d,a
	ret
__endasm;}
