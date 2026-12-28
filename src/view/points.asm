; The corners and the faces of one thing, and the products that the scene uses.
;
; int16_t scale(int16_t a, int16_t b) __z88dk_callee;
;   a * b / 16384, to the nearest. b is -16384 to 16384.
; int16_t along(int16_t n) __z88dk_fastcall;    n * part / 128
; int16_t sine16(uint16_t angle) __z88dk_fastcall;
; void matrix_down(uint8_t n) __z88dk_fastcall;  thing_m >> n, all 9
; void points_make(void);
;   reads groups of corners at _part_at until a 0, and leaves _part_at after it.
;   _thing_m: 9 words, _thing_x, _thing_y, _thing_z: the middle, from the eye.
; void parts_make(void);
;   reads the parts at _part_at until a 0 and adds the faces that are seen to
;   the list. _part_paint, _part_side: a byte for each part. _part_yaw: the yaw
;   of the thing.
;
; A corner has 5 bytes in _corners: where it is off the screen (1 left, 2 right,
; 4 above, 8 below, 128 behind the near plane), x, y. The original gives a
; corner as its number * 5, so that is its offset. _deep has x, y, z of each,
; 6 bytes, for the faces that go through the near plane: parts_cut in scene.c.
; All keep IX.

SECTION BANK_17

PUBLIC _scale
PUBLIC _sine16
PUBLIC _matrix_down
PUBLIC _outside_view
PUBLIC _rough_s
PUBLIC _rough_c
PUBLIC _rough_x
PUBLIC _rough_z
PUBLIC _rough_size
PUBLIC _points_make
PUBLIC _points_level
PUBLIC _part_turn
PUBLIC _part_shift
PUBLIC _part_same
PUBLIC _scale_part
PUBLIC _parts_make
PUBLIC _part_at
PUBLIC _part_paint
PUBLIC _part_side
PUBLIC _part_yaw
PUBLIC _part_colour
PUBLIC _part_front
PUBLIC _part_flat
PUBLIC _part_deep
PUBLIC _along
EXTERN _part
PUBLIC _thing_m
PUBLIC _thing_x
PUBLIC _thing_y
PUBLIC _thing_z
PUBLIC _corners
PUBLIC _deep
EXTERN _sine_table
EXTERN _list_end
EXTERN _face_cut

defc NEAR = 128
defc BEHIND = 0x80

; Like the tables of fill.asm. over: 65536 * 256 / n for n from 256 to 511.
defc over_low = 0xF800
defc over_high = 0xF900
defc _corners = 0xFF00

_scale:
    pop bc
    pop hl
    pop de
    push bc
; HL = HL * DE / 16384. Changes all but IX and IY.
scale_go:
    ld a,h
    xor d
    push af
    bit 7,h
    jr z,scale_h
    xor a
    sub l
    ld l,a
    sbc a,a
    sub h
    ld h,a
scale_h:
    bit 7,d
    jr z,scale_d
    xor a
    sub e
    ld e,a
    sbc a,a
    sub d
    ld d,a
scale_d:
    ld b,d
    ld c,e
    ld d,l
    mul d,e
    ld a,d
    ld e,c
    ld d,h
    mul d,e
    add de,a
    push de
    ld d,l
    ld e,b
    mul d,e
    ex (sp),hl
    add hl,de
    pop de
    ld e,b
    mul d,e
    ld a,h
    add de,a
    ld a,l
    add a,0x20
    jr nc,scale_near
    inc de
scale_near:
    rla
    rl e
    rl d
    rla
    rl e
    rl d
    pop af
    ex de,hl
    ret p
    xor a
    sub l
    ld l,a
    sbc a,a
    sub h
    ld h,a
    ret

; int16_t scale_part(int16_t a, int16_t b) __z88dk_callee: 16384 * a / b, for a
; between 0 and b, both above 0 or both below.
_scale_part:
    pop bc
    pop hl
    pop de
    push bc
    bit 7,d
    jr z,share_up
    xor a
    sub e
    ld e,a
    sbc a,a
    sub d
    ld d,a
    xor a
    sub l
    ld l,a
    sbc a,a
    sub h
    ld h,a
share_up:
    ld bc,0
    ld a,14
share_next:
    sla c
    rl b
    add hl,hl
    or a
    sbc hl,de
    jr nc,share_one
    add hl,de
    dec a
    jr nz,share_next
    jr share_done
share_one:
    inc c
    dec a
    jr nz,share_next
share_done:
    ld h,b
    ld l,c
    ret

; HL = HL * part / 128, cut towards zero.
_along:
    ld a,(_part)
    ld c,a
    ld a,h
    push af
    or a
    jp p,along_up
    xor a
    sub l
    ld l,a
    sbc a,a
    sub h
    ld h,a
along_up:
    ld d,l
    ld e,c
    mul d,e
    ex de,hl                    ; HL the low product, D the high byte
    ld e,c
    mul d,e
    ld a,h
    add de,a
    ex de,hl                    ; HL the upper 16 of 24 bits, E the rest
    sla e
    adc hl,hl
    pop af
    or a
    ret p
    xor a
    sub l
    ld l,a
    sbc a,a
    sub h
    ld h,a
    ret

_sine16:
    ld c,l                      ; the part of a step
    ld l,h
    ld h,0
    add hl,hl
    ld de,_sine_table
    add hl,de
    ld e,(hl)
    inc hl
    ld d,(hl)
    inc hl
    ld a,c
    or a
    jr z,sine_whole
    ld a,(hl)
    inc hl
    ld h,(hl)
    ld l,a
    or a
    sbc hl,de                   ; the step, -402 to 402
    push de
    bit 7,h
    jr nz,sine_down
    ld d,l
    ld e,c
    mul d,e
    ld a,d
    bit 0,h
    ld h,0
    jr z,sine_up
    ld l,c
    add hl,a
    jr sine_add
sine_up:
    ld l,a
sine_add:
    pop de
    add hl,de
    ret
sine_down:
    xor a
    sub l
    ld l,a
    sbc a,a
    sub h
    ld h,a
    ld d,l
    ld e,c
    mul d,e
    ld a,d
    bit 0,h
    ld h,0
    jr z,sine_low
    ld l,c
    add hl,a
    jr sine_sub
sine_low:
    ld l,a
sine_sub:
    ex de,hl
    pop hl
    or a
    sbc hl,de
    ret
sine_whole:
    ex de,hl
    ret

; uint8_t outside_view(void): 1 when the high bytes rough_x and rough_z, turned by
; rough_s and rough_c, are more than rough_size behind the eye or beside the view.
_outside_view:
    ld bc,(_rough_x)            ; C: x, B: z
    ld a,(_rough_s)
    ld d,a
    ld e,c
    call product_small
    push de
    ld a,(_rough_c)
    ld d,a
    ld e,b
    call product_small
    pop hl
    add hl,de
    add hl,hl
    ld a,(_rough_size)
    add a,h
    jp m,outside_yes
    push hl                     ; H: how deep
    ld a,(_rough_c)
    ld d,a
    ld e,c
    call product_small
    push de
    ld a,(_rough_s)
    ld d,a
    ld e,b
    call product_small
    pop hl
    or a
    sbc hl,de
    add hl,hl
    ld a,h
    pop hl
    or a
    jp p,outside_side
    neg
outside_side:
    ld l,a
    ld a,(_rough_size)
    sra h
    add a,h
    sub l
    jp m,outside_yes
    ld l,0
    ret
outside_yes:
    ld l,1
    ret

; DE = D * E, with signs. Keeps BC.
product_small:
    ld h,d
    ld l,e
    mul d,e
    ld a,d
    bit 7,h
    jr z,small_e
    sub l
small_e:
    bit 7,l
    jr z,small_put
    sub h
small_put:
    ld d,a
    ret

_matrix_down:
    ld a,l
    or a
    ret z
    ld hl,_thing_m + 1
    ld c,9
down_next:
    ld b,a
down_one:
    sra (hl)
    dec hl
    rr (hl)
    inc hl
    djnz down_one
    inc hl
    inc hl
    dec c
    jr nz,down_next
    ret

; DE = the word at HL * C / 256, cut towards zero. HL goes on by 2.
product:
    ld e,(hl)
    inc hl
    ld d,(hl)
    inc hl
product_go:                     ; the same for the word DE. Keeps HL and C
    ld a,d
    or e
    ret z
    ld a,d
    xor c
    ld b,a                      ; the sign
    bit 7,d
    jr z,product_m
    xor a
    sub e
    ld e,a
    sbc a,a
    sub d
    ld d,a
product_m:
    ld a,c
    or a
    jp p,product_c
    neg
product_c:
    push hl
    ld h,d
    ld d,a
    ld l,a
    mul d,e
    ld a,d
    ld d,h
    ld e,l
    mul d,e
    add de,a
    pop hl
    bit 7,b
    ret z
    xor a
    sub e
    ld e,a
    sbc a,a
    sub d
    ld d,a
    ret

_points_make:
    push ix
    push iy
    ld ix,_corners
    ld iy,_deep
group:
    ld hl,(_part_at)
    ld a,(hl)
    inc hl
    or a
    jp z,points_done
    ld (flags),a
    ld a,(hl)
    inc hl
    ld (corner_x),a
    ld a,(hl)
    inc hl
    ld (corner_y),a
    ld a,(hl)
    inc hl
    ld (corner_z),a
    ld (_part_at),hl
    ; three sums, and twice each product for the changes of sign
    ld hl,_thing_m + 0
    ld a,(corner_x)
    ld c,a
    call product
    push hl
    ex de,hl
    ld (sum_0),hl
    add hl,hl
    ld (twice_xx),hl
    pop hl
    ld a,(corner_y)
    ld c,a
    call product
    push hl
    ex de,hl
    ld (sum_1),hl
    add hl,hl
    ld (twice_xy),hl
    pop hl
    ld a,(corner_z)
    ld c,a
    call product
    push hl
    ex de,hl
    ld (sum_2),hl
    add hl,hl
    ld (twice_xz),hl
    pop hl
    ld hl,(sum_0)
    ld de,(sum_1)
    add hl,de
    ld de,(sum_2)
    add hl,de
    ld de,(_thing_x)
    add hl,de
    ld (at_x),hl
    ld hl,_thing_m + 6
    ld a,(corner_x)
    ld c,a
    call product
    push hl
    ex de,hl
    ld (sum_0),hl
    add hl,hl
    ld (twice_yx),hl
    pop hl
    ld a,(corner_y)
    ld c,a
    call product
    push hl
    ex de,hl
    ld (sum_1),hl
    add hl,hl
    ld (twice_yy),hl
    pop hl
    ld a,(corner_z)
    ld c,a
    call product
    push hl
    ex de,hl
    ld (sum_2),hl
    add hl,hl
    ld (twice_yz),hl
    pop hl
    ld hl,(sum_0)
    ld de,(sum_1)
    add hl,de
    ld de,(sum_2)
    add hl,de
    ld de,(_thing_y)
    add hl,de
    ld (at_y),hl
    ld hl,_thing_m + 12
    ld a,(corner_x)
    ld c,a
    call product
    push hl
    ex de,hl
    ld (sum_0),hl
    add hl,hl
    ld (twice_zx),hl
    pop hl
    ld a,(corner_y)
    ld c,a
    call product
    push hl
    ex de,hl
    ld (sum_1),hl
    add hl,hl
    ld (twice_zy),hl
    pop hl
    ld a,(corner_z)
    ld c,a
    call product
    push hl
    ex de,hl
    ld (sum_2),hl
    add hl,hl
    ld (twice_zz),hl
    pop hl
    ld hl,(sum_0)
    ld de,(sum_1)
    add hl,de
    ld de,(sum_2)
    add hl,de
    ld de,(_thing_z)
    add hl,de
    ld (at_z),hl
    ; bit by bit, one change of sign from each to the next
    ld a,(flags)
    bit 0,a
    call nz,point
    res 0,a
    or a
    jp z,group
    ld hl,(at_x)
    ld de,(twice_xx)
    or a
    sbc hl,de
    ld (at_x),hl
    ld hl,(at_y)
    ld de,(twice_yx)
    or a
    sbc hl,de
    ld (at_y),hl
    ld hl,(at_z)
    ld de,(twice_zx)
    or a
    sbc hl,de
    ld (at_z),hl
    bit 1,a
    call nz,point
    res 1,a
    or a
    jp z,group
    ld hl,(at_x)
    ld de,(twice_xy)
    or a
    sbc hl,de
    ld (at_x),hl
    ld hl,(at_y)
    ld de,(twice_yy)
    or a
    sbc hl,de
    ld (at_y),hl
    ld hl,(at_z)
    ld de,(twice_zy)
    or a
    sbc hl,de
    ld (at_z),hl
    bit 3,a
    call nz,point
    res 3,a
    or a
    jp z,group
    ld hl,(at_x)
    ld de,(twice_xx)
    add hl,de
    ld (at_x),hl
    ld hl,(at_y)
    ld de,(twice_yx)
    add hl,de
    ld (at_y),hl
    ld hl,(at_z)
    ld de,(twice_zx)
    add hl,de
    ld (at_z),hl
    bit 2,a
    call nz,point
    res 2,a
    or a
    jp z,group
    ld hl,(at_x)
    ld de,(twice_xz)
    or a
    sbc hl,de
    ld (at_x),hl
    ld hl,(at_y)
    ld de,(twice_yz)
    or a
    sbc hl,de
    ld (at_y),hl
    ld hl,(at_z)
    ld de,(twice_zz)
    or a
    sbc hl,de
    ld (at_z),hl
    bit 6,a
    call nz,point
    res 6,a
    or a
    jp z,group
    ld hl,(at_x)
    ld de,(twice_xx)
    or a
    sbc hl,de
    ld (at_x),hl
    ld hl,(at_y)
    ld de,(twice_yx)
    or a
    sbc hl,de
    ld (at_y),hl
    ld hl,(at_z)
    ld de,(twice_zx)
    or a
    sbc hl,de
    ld (at_z),hl
    bit 7,a
    call nz,point
    res 7,a
    or a
    jp z,group
    ld hl,(at_x)
    ld de,(twice_xy)
    add hl,de
    ld (at_x),hl
    ld hl,(at_y)
    ld de,(twice_yy)
    add hl,de
    ld (at_y),hl
    ld hl,(at_z)
    ld de,(twice_zy)
    add hl,de
    ld (at_z),hl
    bit 5,a
    call nz,point
    res 5,a
    or a
    jp z,group
    ld hl,(at_x)
    ld de,(twice_xx)
    add hl,de
    ld (at_x),hl
    ld hl,(at_y)
    ld de,(twice_yx)
    add hl,de
    ld (at_y),hl
    ld hl,(at_z)
    ld de,(twice_zx)
    add hl,de
    ld (at_z),hl
    bit 4,a
    call nz,point
    jp group
points_done:
    ld (_part_at),hl
    pop iy
    pop ix
    ret

; void points_level(void): points_make for a thing that stands level, seen by a
; car that stands level.
;   _part_turn: the yaw of the thing less that of the car. _part_shift: its size.
; Only x and z turn. Corners one above the other share both, so the depth and
; the place across are found once, for each of the four signs of x and z, and
; kept in ways: whether it is there, the code, x, over, shift, and from 8 on
; x and z before the division.
_points_level:
    push ix
    push iy
    ld a,(_part_same)
    or a
    jr nz,level_turned
    ld hl,(_part_turn)
    call _sine16
    ex de,hl
    ld a,(_part_shift)
    neg
    add a,5
    ld b,a
    bsra de,b
    ld (level_s),de
    ld hl,(_part_turn)
    ld a,h
    add a,0x40
    ld h,a
    push bc
    call _sine16
    pop bc
    ex de,hl
    bsra de,b
    ld (level_c),de
level_turned:
    ld ix,_corners
    ld hl,_deep
    ld (deep_at),hl
level_group:
    ld hl,(_part_at)
    ld a,(hl)
    inc hl
    or a
    jp z,points_done
    ld (flags),a
    ld a,(hl)
    inc hl
    ld (corner_x),a
    ld e,(hl)                   ; y only grows
    inc hl
    ld a,(hl)
    inc hl
    ld (corner_z),a
    ld (_part_at),hl
    ld a,e
    rla
    sbc a,a
    ld d,a
    ld a,(_part_shift)
    inc a
    ld b,a
    bsla de,b
    ld hl,(_thing_y)
    add hl,de
    ld (level_up),hl
    ld hl,(_thing_y)
    or a
    sbc hl,de
    ld (level_down),hl
    xor a
    ld (ways),a
    ld (ways + 16),a
    ld (ways + 32),a
    ld (ways + 48),a
    ld a,(corner_x)
    ld c,a
    ld de,(level_c)
    call product_go
    ld (level_xx),de
    ld de,(level_s)
    call product_go
    ld (level_zx),de            ; taken off where the other is added
    ld a,(corner_z)
    ld c,a
    ld de,(level_s)
    call product_go
    ld (level_xz),de
    ld de,(level_c)
    call product_go
    ld (level_zz),de
    ld a,(flags)
    bit 0,a
    jr z,level_not_0
    ld iy,ways + 0
    ld a,(iy+0)
    or a
    call z,level_way_0
    ld hl,(level_up)
    call level_point
    ld a,(flags)
level_not_0:
    bit 1,a
    jr z,level_not_1
    ld iy,ways + 16
    ld a,(iy+0)
    or a
    call z,level_way_1
    ld hl,(level_up)
    call level_point
    ld a,(flags)
level_not_1:
    bit 3,a
    jr z,level_not_3
    ld iy,ways + 16
    ld a,(iy+0)
    or a
    call z,level_way_1
    ld hl,(level_down)
    call level_point
    ld a,(flags)
level_not_3:
    bit 2,a
    jr z,level_not_2
    ld iy,ways + 0
    ld a,(iy+0)
    or a
    call z,level_way_0
    ld hl,(level_down)
    call level_point
    ld a,(flags)
level_not_2:
    bit 6,a
    jr z,level_not_6
    ld iy,ways + 48
    ld a,(iy+0)
    or a
    call z,level_way_3
    ld hl,(level_down)
    call level_point
    ld a,(flags)
level_not_6:
    bit 7,a
    jr z,level_not_7
    ld iy,ways + 32
    ld a,(iy+0)
    or a
    call z,level_way_2
    ld hl,(level_down)
    call level_point
    ld a,(flags)
level_not_7:
    bit 5,a
    jr z,level_not_5
    ld iy,ways + 32
    ld a,(iy+0)
    or a
    call z,level_way_2
    ld hl,(level_up)
    call level_point
    ld a,(flags)
level_not_5:
    bit 4,a
    jr z,level_not_4
    ld iy,ways + 48
    ld a,(iy+0)
    or a
    call z,level_way_3
    ld hl,(level_up)
    call level_point
    ld a,(flags)
level_not_4:
    jp level_group

level_way_0:
    ld hl,(_thing_z)
    ld de,(level_zx)
    or a
    sbc hl,de
    ld de,(level_zz)
    add hl,de
    ld (iy+10),l
    ld (iy+11),h
    ld hl,(_thing_x)
    ld de,(level_xx)
    add hl,de
    ld de,(level_xz)
    add hl,de
    jr level_way
level_way_1:
    ld hl,(_thing_z)
    ld de,(level_zx)
    add hl,de
    ld de,(level_zz)
    add hl,de
    ld (iy+10),l
    ld (iy+11),h
    ld hl,(_thing_x)
    ld de,(level_xx)
    or a
    sbc hl,de
    ld de,(level_xz)
    add hl,de
    jr level_way
level_way_2:
    ld hl,(_thing_z)
    ld de,(level_zx)
    add hl,de
    ld de,(level_zz)
    or a
    sbc hl,de
    ld (iy+10),l
    ld (iy+11),h
    ld hl,(_thing_x)
    ld de,(level_xx)
    or a
    sbc hl,de
    ld de,(level_xz)
    or a
    sbc hl,de
    jr level_way
level_way_3:
    ld hl,(_thing_z)
    ld de,(level_zx)
    or a
    sbc hl,de
    ld de,(level_zz)
    or a
    sbc hl,de
    ld (iy+10),l
    ld (iy+11),h
    ld hl,(_thing_x)
    ld de,(level_xx)
    add hl,de
    ld de,(level_xz)
    or a
    sbc hl,de
level_way:                      ; HL is x, z is there: its place on the screen goes to IY
    ld (iy+8),l
    ld (iy+9),h
    ld l,(iy+10)
    ld h,(iy+11)
    ld a,h
    or a
    jp m,level_behind
    jr nz,level_far
    bit 7,l
    jr z,level_behind
level_far:
    call depth
    ld l,(iy+8)
    ld h,(iy+9)
    call divide
    ld de,128
    add hl,de
    ld (iy+2),l
    ld (iy+3),h
    ld b,0
    ld a,h
    or a
    jr z,level_way_put
    ld b,1
    jp m,level_way_put
    ld b,2
level_way_put:
    ld (iy+1),b
    ld (iy+0),1
    ld hl,(over)
    ld (iy+4),l
    ld (iy+5),h
    ld a,(shift)
    ld (iy+6),a
    ret

level_behind:
    ld (iy+0),BEHIND
    ret

; A corner at the height HL, with the way IY.
level_point:
    ld a,(_part_deep)
    or a
    jr z,level_shallow
    ex de,hl
    ld hl,(deep_at)
    ld a,(iy+8)
    ld (hl),a
    inc hl
    ld a,(iy+9)
    ld (hl),a
    inc hl
    ld (hl),e
    inc hl
    ld (hl),d
    inc hl
    ld a,(iy+10)
    ld (hl),a
    inc hl
    ld a,(iy+11)
    ld (hl),a
    inc hl
    ld (deep_at),hl
    ex de,hl
    bit 7,(iy+0)
    jr z,level_shallow
    ld (ix+0),BEHIND
    ld de,5
    add ix,de
    ret
level_shallow:
    ld e,(iy+4)
    ld d,(iy+5)
    ld (over),de
    ld a,(iy+6)
    ld (shift),a
    call divide
    ld de,64
    add hl,de
    ld (ix+3),l
    ld (ix+4),h
    ld b,(iy+1)
    ld a,h
    or a
    jr nz,level_out
    bit 7,l
    jr z,level_put
    set 3,b
    jr level_put
level_out:
    set 2,b
    jp m,level_put
    res 2,b
    set 3,b
level_put:
    ld (ix+0),b
    ld a,(iy+2)
    ld (ix+1),a
    ld a,(iy+3)
    ld (ix+2),a
    ld de,5
    add ix,de
    ret

; One corner: at_x, at_y, at_z go to _deep, and what is on the screen to _corners.
; Keeps A.
point:
    push af
    ld a,(_part_deep)
    or a
    jr z,point_shallow
    ld hl,(at_x)
    ld (iy+0),l
    ld (iy+1),h
    ld hl,(at_y)
    ld (iy+2),l
    ld (iy+3),h
    ld hl,(at_z)
    ld (iy+4),l
    ld (iy+5),h
    ld de,6
    add iy,de
point_shallow:
    ld hl,(at_z)
    ld a,h
    or a
    jp m,point_behind
    jr nz,point_far
    bit 7,l
    jp z,point_behind
point_far:
    call depth
    ld hl,(at_x)
    call divide
    ld de,128
    add hl,de
    ld (ix+1),l
    ld (ix+2),h
    ld b,0
    ld a,h
    or a
    jr z,point_x
    ld b,1                      ; ld keeps the sign
    jp m,point_x
    ld b,2
point_x:
    push bc
    ld hl,(at_y)
    call divide
    pop bc
    ld de,64
    add hl,de
    ld (ix+3),l
    ld (ix+4),h
    ld a,h
    or a
    jr nz,point_out
    bit 7,l
    jr z,point_y
    set 3,b
    jr point_y
point_out:
    set 2,b
    jp m,point_y
    res 2,b
    set 3,b
point_y:
    ld (ix+0),b
point_next:
    ld de,5
    add ix,de
    pop af
    ret
point_behind:
    ld (ix+0),BEHIND
    jr point_next

; Sets over and shift for the depth HL, 128 or more.
depth:
    ld a,h
    or a
    jr nz,depth_far
    add hl,hl                   ; 128 to 255: twice it is the index, and the result is doubled
    ld c,0xFF
    jr depth_index
depth_far:                      ; shift it to 256 to 511, and count
    ld bc,0
    cp 2
    jr c,depth_index
    inc b
    cp 4
    jr c,depth_shift
    inc b
    cp 8
    jr c,depth_shift
    inc b
    cp 16
    jr c,depth_shift
    inc b
    cp 32
    jr c,depth_shift
    inc b
    cp 64
    jr c,depth_shift
    inc b
depth_shift:
    ld c,b
    ex de,hl
    bsrl de,b
    ex de,hl
depth_index:
    ld h,(over_low / 256) & 0xFF
    ld a,(hl)
    inc h
    ld d,(hl)
    ld e,a
    ld (over),de
    ld a,c
    ld (shift),a
    ret

; HL = HL * over / 65536 >> shift, at most 16383 either way.
divide:
    ld a,h
    push af
    or a
    jp p,divide_abs
    xor a
    sub l
    ld l,a
    sbc a,a
    sub h
    ld h,a
divide_abs:
    ld bc,(over)                ; HL * BC: the high word, and the bit below it.
    ld d,h                      ; The product of the low bytes is too small to count
    ld e,c
    mul d,e
    push de
    ld d,l
    ld e,b
    mul d,e
    ex (sp),hl
    add hl,de
    pop de                      ; D is the high byte of the way
    ld e,b
    push af                     ; the carry of the middle sum
    mul d,e
    ld a,h
    add de,a
    pop af
    jr nc,divide_mid
    inc d
divide_mid:
    ld a,(shift)
    or a
    jr z,divide_round
    jp p,divide_right
    sla l                       ; z below 256: doubled
    rl e
    rl d
    jr c,divide_most
    bit 7,d
    jr nz,divide_most
    jr divide_limit
divide_right:
    dec a
    ld b,a
    bsrl de,b
    srl d
    rr e
    jr nc,divide_limit
    inc de
    jr divide_limit
divide_round:
    sla l
    jr nc,divide_limit
    inc de
divide_limit:
    ld a,d
    cp 0x40
    jr c,divide_sign
divide_most:
    ld de,0x3FFF
divide_sign:
    pop af
    ex de,hl
    or a
    ret p
    xor a
    sub l
    ld l,a
    sbc a,a
    sub h
    ld h,a
    ret

_parts_make:
    push ix
    push iy
    xor a
    ld (_part_front),a
part:
    ld hl,(_part_at)
    ld a,(hl)
    or a
    jp z,parts_done
    inc hl
    ld c,a                      ; C: its first byte
    and 15
    ld b,a                      ; B: corners
    ld (count),a
    push hl
    ld a,b
    add hl,a
    ld (_part_at),hl            ; the next part
    ld hl,(_part_paint)
    ld a,(hl)
    inc hl
    ld (_part_paint),hl
    add a,a
    add a,a
    add a,a
    ld (_part_colour),a
    ld hl,(_part_side)
    ld a,(hl)
    inc hl
    ld (_part_side),hl
    pop hl
    bit 7,c
    jr z,face
    ; a row of lines: with bit 6 only when the face before it is seen
    bit 6,c
    jr z,line_part
    ld a,(_part_front)
    or a
    jp z,part
line_part:
    call all_codes
    ld a,d
    or a
    jp nz,part                  ; all off one side
    bit 7,e
    jp nz,part
    ld a,(_part_colour)
    or 7
    ld c,a
    ld a,(count)
    or 0x80
    call part_write
    jp part

face:
    ld c,a                      ; the side that it looks to
    xor a
    ld (_part_front),a
    call all_codes
    ld a,d
    or a
    jp nz,part
    ld a,c
    ld (_part_side_now),a
    bit 7,e
    jr nz,face_near
    ld a,(_part_flat)
    or a
    jr nz,face_seen
    ld a,e
    or a
    push af
    call z,turned_small
    jr nc,face_test
    pop af
    jr face_seen
face_test:
    pop af
    jp z,part
    call turned
    jp nc,part
face_seen:
    ld a,1
    ld (_part_front),a
    call shade
    ld a,(count)
    call part_write
    jp part

face_near:                      ; it goes through the near plane
    call shade
    ld a,c
    ld (_part_colour),a
    ld a,(count)
    ld b,a
    push hl                     ; void face_cut(uint8_t *corners, uint8_t count)
    ld c,b
    ld b,0
    pop hl
    push bc
    push hl
    call _face_cut
    pop bc
    pop bc
    jp part

parts_done:
    pop iy
    pop ix
    ret

; Over the B corners at HL: D all that they share of where they are off the
; screen, E all that any has. Keeps HL and C.
all_codes:
    push hl
    push bc
    ld de,0x8F00
codes_next:
    ld a,(hl)
    inc hl
    push hl
    ld l,a
    ld h,(_corners / 256) & 0xFF
    ld a,(hl)
    pop hl
    ld c,a
    or e
    ld e,a
    ld a,c
    and d
    ld d,a
    djnz codes_next
    pop bc
    pop hl
    ret

; C = the colour with its shade: by where the side looks and the yaw.
shade:
    push hl
    ld a,(_part_side_now)
    cp 254
    jr nc,shade_flat
    add a,a
    ld hl,_part_yaw
    add a,(hl)
    sub 0x88                    ; the sun is at yaw 0xA8
    swapnib
    and 15
    ld hl,shades
    add hl,a
    ld a,(hl)
    jr shade_put
shade_flat:
    ld a,5
    jr nz,shade_put             ; 255 is up
    ld a,1
shade_put:
    ld hl,_part_colour
    or (hl)
    ld c,a
    pop hl
    ret
shades:
    defb 5, 6, 6, 6, 5, 4, 3, 2, 1, 1, 1, 1, 2, 3, 4, 5

; Writes a part to the list: A its count, C its colour, HL its corners.
part_write:
    ld de,(_list_end)
    ld (de),a
    inc de
    ld b,a
    ld a,c
    ld (de),a
    inc de
    ld a,b
    and 15
    ld b,a
write_next:
    ld a,(hl)
    inc hl
    push hl
    inc a
    ld l,a
    ld h,(_corners / 256) & 0xFF
    ldi
    ldi
    ldi
    ldi
    inc bc
    inc bc
    inc bc
    inc bc
    pop hl
    djnz write_next
    ld (_list_end),de
    ret

; turned, for a face that is all on the screen. No way is over 255, so the
; products are small. Changes IY.
turned_small:
    push hl
    ld a,(count)
    cp 5
    ld a,1
    jr c,small_step
    inc a
small_step:
    ld c,a
    ld b,0
    ld a,(hl)
    add hl,bc
    ld d,(hl)
    add hl,bc
    ld e,(hl)
    ld h,(_corners / 256) & 0xFF
    ld l,a
    inc l
    ld b,(hl)
    inc l
    inc l
    ld c,(hl)                   ; B, C: the first
    ld l,d
    inc l
    ld d,(hl)
    inc l
    inc l
    ld a,(hl)
    ld l,e
    ld e,a                      ; D, E: the second
    inc l
    ld a,(hl)
    inc l
    inc l
    ld l,(hl)
    ld h,a                      ; H, L: the third
    ld iy,0
    ld a,d
    sub b
    jr nc,small_1
    neg
    inc iyl
small_1:
    ld b,a                      ; x1 - x0
    ld a,l
    sub e
    jr nc,small_2
    neg
    inc iyl
small_2:
    ld l,a                      ; y2 - y1
    ld a,e
    sub c
    jr nc,small_3
    neg
    inc iyh
small_3:
    ld c,a                      ; y1 - y0
    ld a,h
    sub d
    jr nc,small_4
    neg
    inc iyh
small_4:
    ld d,a
    ld e,c
    mul d,e
    ld h,b
    ex de,hl                    ; HL the second product
    mul d,e                     ; DE the first
    ld a,iyl
    xor iyh
    rra
    ld a,iyl
    jr c,small_signs
    rra
    jr nc,small_order
    ex de,hl
small_order:
    or a
    sbc hl,de
    pop hl
    ret
small_signs:
    rra
    ccf
    pop hl
    ret

; Carry when the face at HL is seen from its front. Its corners 0, 1, 2, or
; 0, 2, 4 with more than 4 corners. Keeps HL.
turned:
    push hl
    ld a,(count)
    cp 5
    ld a,1
    jr c,turned_step
    inc a
turned_step:
    ld c,a
    ld b,0
    ld a,(hl)
    add hl,bc
    ld d,(hl)
    add hl,bc
    ld e,(hl)
    push de
    ld l,a
    call corner_get             ; BC x, DE y of the first
    ld (first_x),bc
    ld (first_y),de
    pop hl
    push hl
    ld l,h
    call corner_get
    ld (second_x),bc
    ld (second_y),de
    pop hl
    call corner_get
    ld (third_x),bc
    ld (third_y),de
    ; (x1 - x0) * (y2 - y1) > (y1 - y0) * (x2 - x1)
    ld hl,(third_y)
    ld de,(second_y)
    or a
    sbc hl,de
    push hl
    ld hl,(second_x)
    ld de,(first_x)
    or a
    sbc hl,de
    pop de
    call times                  ; BC:HL
    push bc
    push hl
    ld hl,(third_x)
    ld de,(second_x)
    or a
    sbc hl,de
    push hl
    ld hl,(second_y)
    ld de,(first_y)
    or a
    sbc hl,de
    pop de
    call times
    pop de
    or a
    sbc hl,de                   ; the second product less the first: below 0 is seen
    ex (sp),hl
    ld d,b
    ld e,c
    ex de,hl
    sbc hl,de
    pop de
    ld a,h
    rla                         ; its sign is the carry
    pop hl
    ret

corner_get:
    ld h,(_corners / 256) & 0xFF
    inc l
    ld c,(hl)
    inc l
    ld b,(hl)
    inc l
    ld e,(hl)
    inc l
    ld d,(hl)
    ret

; BC:HL = HL * DE, with signs.
times:
    ld a,h
    xor d
    push af
    bit 7,h
    jr z,times_h
    xor a
    sub l
    ld l,a
    sbc a,a
    sub h
    ld h,a
times_h:
    bit 7,d
    jr z,times_d
    xor a
    sub e
    ld e,a
    sbc a,a
    sub d
    ld d,a
times_d:
    ld b,d
    ld c,e
    ld d,l
    mul d,e
    ld a,e
    ld (times_low),a
    ld a,d
    ld e,c
    ld d,h
    mul d,e
    add de,a
    push de
    ld d,l
    ld e,b
    mul d,e
    ex (sp),hl
    add hl,de
    pop de
    ld e,b
    mul d,e
    ld a,h
    add de,a
    ld b,d
    ld c,e
    ld h,l
    ld a,(times_low)
    ld l,a
    pop af
    or a
    ret p
    xor a
    sub l
    ld l,a
    ld a,0
    sbc a,h
    ld h,a
    ld a,0
    sbc a,c
    ld c,a
    ld a,0
    sbc a,b
    ld b,a
    ret

_rough_x:       defb 0                  ; these two are read as a word
_rough_z:       defb 0
_rough_s:       defb 0
_rough_c:       defb 0
_rough_size:    defb 0
_part_at:       defw 0
_part_paint:    defw 0
_part_side:     defw 0
_part_yaw:      defb 0
_part_colour:   defb 0
_part_side_now: defb 0
_thing_m:       defs 18
_thing_x:       defw 0
_thing_y:       defw 0
_thing_z:       defw 0
flags:          defb 0
corner_x:       defb 0
corner_y:       defb 0
corner_z:       defb 0
sum_0:          defw 0
sum_1:          defw 0
sum_2:          defw 0
twice_xx:       defw 0
twice_xy:       defw 0
twice_xz:       defw 0
twice_yx:       defw 0
twice_yy:       defw 0
twice_yz:       defw 0
twice_zx:       defw 0
twice_zy:       defw 0
twice_zz:       defw 0
at_x:           defw 0
at_y:           defw 0
at_z:           defw 0
over:           defw 0
shift:          defb 0
_part_front:    defb 0
_part_flat:     defb 0
_part_deep:     defb 0
_part_turn:     defw 0
_part_shift:    defb 0
_part_same:     defb 0
level_s:        defw 0
level_c:        defw 0
level_up:       defw 0
level_down:     defw 0
level_xx:       defw 0
level_xz:       defw 0
level_zx:       defw 0
level_zz:       defw 0
ways:           defs 64
deep_at:        defw 0
count:          defb 0
first_x:        defw 0
first_y:        defw 0
second_x:       defw 0
second_y:       defw 0
third_x:        defw 0
third_y:        defw 0
times_low:      defb 0
_deep:          defs 6 * 52
