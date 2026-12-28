; void near_scan(void): the addresses of the pieces of the track that are nearer
; than 27 * 256 to the car in x and in z go to near_pieces, and how many to
; near_count. The C is in track.c. Slot 3 has the track. Keeps IX.

SECTION BANK_16

PUBLIC _near_scan
EXTERN _near_pieces
EXTERN _near_count
EXTERN _drive

defc TRACK = 0xAA38 - 0x4000
defc FAR = 27
defc MOST = 80

_near_scan:
    ld hl,(_drive)
    ld b,h
    ld c,l                      ; BC: x of the car
    exx
    ld hl,(_drive + 4)
    ld b,h
    ld c,l                      ; BC': z
    ld de,_near_pieces
    exx
    ld hl,TRACK
    ld iyl,0
scan_next:
    ld e,(hl)
    inc hl
    ld a,(hl)
    cp 0x80
    jr z,scan_done
    ld d,a
    ld a,e
    sub c
    ld a,d
    sbc a,b
    add a,FAR
    cp FAR * 2
    jr nc,scan_far
    inc hl
    inc hl
    inc hl
    ld a,(hl)
    inc hl
    exx
    sub c
    exx
    ld a,(hl)
    exx
    sbc a,b
    exx
    add a,FAR
    cp FAR * 2
    jr nc,scan_far_z
    ld a,iyl
    cp MOST
    jr nc,scan_far_z
    inc iyl
    push hl
    ld de,0x4000 - 5
    add hl,de
    push hl
    exx
    pop hl
    ld a,l
    ld (de),a
    inc de
    ld a,h
    ld (de),a
    inc de
    exx
    pop hl
scan_far_z:
    inc hl
    inc hl
    inc hl
    jr scan_next
scan_far:
    ld a,7
    add hl,a
    jr scan_next
scan_done:
    ld a,iyl
    ld (_near_count),a
    ret
