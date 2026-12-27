; The interrupts, in main memory: the frame counter, and the speaker.
;
; CTC channel 0 times each change of the speaker, so the tones have the pitch of
; the original while the program goes on. A tick is 16 T-states of 28 MHz, the
; CTC's own. The notes come from a ring of 256 entries at NOTES, a page for each
; of: ticks low, ticks high, edges low, edges high (machine.c, note). After each
; wait of `ticks` the speaker changes, `edges` times. When the ring is empty the
; CTC stops.

SECTION code_user

PUBLIC _frame_isr
PUBLIC _note_isr
PUBLIC _note_start
PUBLIC _note_in
PUBLIC _note_out
PUBLIC _note_busy

EXTERN _frames

defc NOTES = 0x5000             ; pages.h
defc CTC0 = 0x183B
defc RUN = 0x87                 ; interrupt, timer / 16, reset, a constant follows
defc RUN_SLOW = 0xA7            ; the same with / 256: 16 ticks
defc EDGE_TICKS = 32            ; from an interrupt to the start of the next wait
defc WAIT_TICKS = 16            ; the same when the speaker does not change

_frame_isr:
    push af
    ld a,(_frames)
    inc a
    ld (_frames),a
    pop af
    ei
    reti

_note_isr:
    push af
    push hl
    ld hl,(left)
    ld a,h
    or l
    jp nz,wait
    ld hl,(count)
    ld a,h
    or l
    jr z,next
    dec hl
    ld (count),hl
    ld a,(level)
    xor 0x10
    ld (level),a
    out (0xFE),a
    ld a,h
    or l
    jr z,next
    ld hl,(ticks)
    ld a,EDGE_TICKS
    jp less

next:
    ld a,(_note_out)
    ld hl,_note_in
    cp (hl)
    jp z,stop
    ld l,a
    ld h,NOTES / 256
    inc a
    ld (_note_out),a
    push de
    ld e,(hl)
    inc h
    ld d,(hl)
    inc h
    ld a,(hl)
    ld (count),a
    inc h
    ld a,(hl)
    ld (count + 1),a
    ex de,hl
    pop de
    ld (ticks),hl
    ld a,EDGE_TICKS + 8
    jp less

wait:
    ld a,WAIT_TICKS
less:                           ; hl = hl - a, and 1 at least
    neg
    add a,l
    ld l,a
    jr c,run
    dec h
    bit 7,h
    jr z,run
    ld hl,1

run:                            ; hl = ticks to wait
    push bc
    ld bc,CTC0
    ld a,h
    cp 2
    jr c,short
    dec h
    ld a,h
    cp 0x10
    jr c,middle
    add hl,0x10000 - 0x0EF0     ; 4080 of them now
    ld (left),hl
    ld h,255
    jr slow
middle:                         ; 256 to 271 stay for later
    ld a,l
    and 0x0F
    ld (left),a
    ld a,1
    ld (left + 1),a
    ld a,l
    and 0xF0
    or h
    swapnib
    ld h,a
slow:
    ld a,RUN_SLOW
    out (c),a
    out (c),h
    jp done
short:
    or a
    jr z,last
    ld a,l                      ; 256 to 511: 128 now
    add a,128
    ld l,a
    jr c,short_left
    dec h
short_left:
    ld (left),hl
    ld h,128
    jr fast
last:
    ld a,l
    ld h,a
    xor a
    ld (left),a
    ld (left + 1),a
fast:
    ld a,RUN
    out (c),a
    out (c),h
done:
    pop bc
    pop hl
    pop af
    ei
    reti

stop:
    push bc
    ld bc,CTC0
    ld a,0x03
    out (c),a
    xor a
    ld (_note_busy),a
    jp done

; Starts the CTC when there is a note and it does not run. It changes AF and BC.
_note_start:
    di
    ld a,1
    ld (_note_busy),a
    ld bc,CTC0
    ld a,RUN
    out (c),a
    ld a,8
    out (c),a
    ei
    ret

SECTION bss_user

_note_in:   defs 1
_note_out:  defs 1
_note_busy: defs 1
left:       defs 2              ; ticks of this wait that the CTC does not have yet
ticks:      defs 2
count:      defs 2              ; changes of the speaker to come
level:      defs 1
