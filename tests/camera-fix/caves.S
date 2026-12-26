@ Two small additions to libexynoscamera3.so, placed behind slot.c's code by patch.py.
	.syntax unified
	.thumb
	.text
@ 1. m_releaseRequestFrame, jumped to from 0x99772 (r6 = result of m_checkStreamBuffer).
@    On flush the camera must give every buffer back. For a RAW stream it finds none (that stream has no buffer manager of
@    its own) and just goes on, so Android waits 5 s for the buffer at every change of mode. Take the buffer from the
@    request itself then: getNumOfOutputBuffer is entry 0x5c, getOutputBuffers 0x60, a camera3_stream_buffer has 20 bytes.
release:
	cbz r6, 4f
	ldr r0, [sp, #0x64]
	ldr r1, [r0]
	ldr r1, [r1, #0x5c]
	blx r1
	mov r7, r0
	ldr r0, [sp, #0x64]
	ldr r1, [r0]
	ldr r1, [r1, #0x60]
	blx r1
	cbz r0, 3f
	ldr r2, [sp, #0x80]
1:	subs r7, #1
	bmi 3f
	ldr r1, [r0]
	cmp r1, r2
	beq 2f
	adds r0, #20
	b 1b
2:	ldr r1, [r0, #4]
	str r1, [sp, #0x84]
	.inst.w 0xf7f0a001		@ b.w 0x99824: report it
3:	ldr r0, [sp, #0x64]
	.inst.w 0xf7f0a002		@ b.w 0x99776: log the error as before
4:	.inst.w 0xf7f0a003		@ b.w 0x997b4: normal way
@ 2. m_NotifyCallback, called from 0x84b3e. At closing, the stream may already be deleted when a late result is reported;
@    its first word is no longer the class table then. Report stream -1, which the caller skips, instead of crashing.
	.balign 4
notify:	ldr r2, 6f
	add r2, pc
	cmp r1, r2
	bne 5f
	ldr r2, [r1, #0x24]
	mov r1, r6
	bx r2
5:	mov.w r2, #-1
	str r2, [r6]
	bx lr
	.balign 4
6:	.word 0x5ab1e000
