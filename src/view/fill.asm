; Fills the polygons of the list.
;
; The view is rows 0 to 127 of Layer 2 in 256x192 mode. The four 8K pages of
; the hidden buffer that hold them are in MMU slots 0 to 3, so the pixel at
; column x of row y is at y * 256 + x. The caller maps them. This code, the
; list and the stack are above 0x8000. Interrupts may stay on: their handler
; must not use the zxnDMA and must not read ROM.
;
; void list_fill(void);
;
; The list is what scene_build makes: a count, a colour, then x and y of each
; corner in 16 bits, clockwise as they are seen. Bit 7 of the count marks a row
; of lines. A count of 0 ends the list.
;
; Clockwise, an edge that goes down is on the right and an edge that goes up is
; on the left. Each edge writes its x for each of its rows in the table of its
; side. Then the rows between the tables are filled, long ones by DMA.

SECTION BANK_17

PUBLIC _list_fill
PUBLIC _bars_fill
PUBLIC _bar_row
PUBLIC _fill_top
PUBLIC _bars
PUBLIC _hills_copy
PUBLIC _hills_from
PUBLIC _hills_to
PUBLIC _hills_rows
PUBLIC _hills_x
PUBLIC _hills_tilt
PUBLIC _hills_top
PUBLIC _tilt_row
PUBLIC _tilt_step
EXTERN _list

defc DMA = 0x6B
defc DMA_FROM = 14              ; a shorter row takes less time without DMA
defc ROWS = 128

; Tables that start on a page, at the top of the bank. view_start in picture.c
; makes the first two: 65536 / n, the low bytes and then the high ones.
; tools/limits.py stops the build when code comes near them.
defc small = 0xF7C0             ; the corners of a polygon in 8 bits
defc reciprocal_low = 0xFA00
defc reciprocal_high = 0xFB00
defc _hills_top = 0xFC00
defc side_left = 0xFD00
defc side_right = 0xFE00

_list_fill:
    push ix
    push iy
    ld hl,dma_fixed
    ld bc,(dma_fixed_end - dma_fixed) * 256 + DMA
    otir
    ld hl,_list
polygon:
    ld a,(hl)
    or a
    jp z,list_done
    inc hl
    ld c,(hl)
    inc hl
    jp m,row_of_lines
    ld b,a
    ld a,c
    ld (colour),a
    ld a,b
    ld (corners),a
    ; Are all corners in the view? Copy them in 8 bits on the way.
    ld de,small
    ld c,0
corner_copy:
    ld a,(hl)
    inc hl
    ld (de),a
    inc e
    ld a,(hl)
    inc hl
    or c
    ld c,a
    ld a,(hl)
    inc hl
    ld (de),a
    inc e
    and 0x80
    or (hl)
    inc hl
    or c
    ld c,a
    djnz corner_copy
    push hl                     ; the next polygon
    or a
    jp nz,large
    ; the first corner again after the last
    ld hl,(small)
    ex de,hl
    ld (hl),e
    inc l
    ld (hl),d
    ld hl,small
    ld iy,0x00FF                ; IYH the last row, IYL the first
    ld a,(corners)
    ld ixl,a
edge:
    ld c,(hl)                   ; from C, B to E, D
    inc l
    ld b,(hl)
    inc l
    ld e,(hl)
    inc l
    ld d,(hl)
    dec l
    ld a,b
    cp iyl
    jr nc,edge_low
    ld iyl,a
edge_low:
    cp iyh
    jr c,edge_high
    ld iyh,a
edge_high:
    ld a,d
    sub b
    jr z,edge_next              ; along a row: its ends are ends of other edges
    push hl
    jr c,edge_up
    ld hl,side_right
    jr edge_walk
edge_up:
    neg
    ex de,hl
    ld d,b
    ld e,c
    ld b,h
    ld c,l
    ld hl,side_left
edge_walk:
    call walk
    pop hl
edge_next:
    dec ixl
    jr nz,edge
    ld a,iyl
    ld l,a
    ld a,(_fill_top)
    cp l
    jr c,edge_top
    ld a,l
    ld (_fill_top),a
edge_top:
    ld a,iyl
    cp iyh
    call nz,rows
    pop hl
    jp polygon

list_done:
    pop iy
    pop ix
    ret

dma_fixed:
    defb 0x83                   ; disable
    defb 0x7D                   ; WR0: A to B, the address of A, the length
    defw colour
    defw 1
    defb 0x64, 0x02             ; WR1: A is memory, fixed, 2 cycles
    defb 0x50, 0x02             ; WR2: B is memory, counts up, 2 cycles
    defb 0x82                   ; WR5: stop at the end
dma_fixed_end:

; One edge from C, B down to E, D, with A = D - B rows. HL is the table.
walk:
    ld l,d
    ld (hl),e                   ; the last row has the corner itself
    ld l,b
    push hl
    ld b,a
    ld h,(reciprocal_low / 256) & 0xFF
    ld l,a
    ld a,e
    sub c
    jr z,walk_straight
    jr c,walk_back
    ld e,(hl)                   ; DE = A * reciprocal / 256
    ld d,a
    mul d,e
    ld e,d
    inc h
    ld l,(hl)
    ld h,a
    ld a,e
    ld d,h
    ld e,l
    mul d,e
    add de,a
    jr walk_go
walk_back:
    neg
    ld e,(hl)
    ld d,a
    mul d,e
    ld e,d
    inc h
    ld l,(hl)
    ld h,a
    ld a,e
    ld d,h
    ld e,l
    mul d,e
    add de,a
    xor a
    sub e
    ld e,a
    sbc a,a
    sub d
    ld d,a
    jr walk_go
walk_straight:
    ld de,0
walk_go:
    ld h,c                      ; x in 8.8, from the middle of the pixel
    ld l,0x80
    ld a,b
    pop bc                      ; the table at the first row
    srl a
    jr nc,walk_even
    ex af,af'
    ld a,h
    ld (bc),a
    inc c
    add hl,de
    ex af,af'
walk_even:
    or a
    ret z
    ld ixh,a
walk_loop:
    ld a,h
    ld (bc),a
    inc c
    add hl,de
    ld a,h
    ld (bc),a
    inc c
    add hl,de
    dec ixh
    jp nz,walk_loop
    ret

; Fills rows IYL to IYH between the two tables.
rows:
    ld a,iyl
    ld h,a
    ld a,(colour)
    ld ixh,a
row:
    ld d,(side_left / 256) & 0xFF
    ld e,h
    ld a,(de)
    ld l,a
    inc d
    ld a,(de)
    sub l
    jr c,row_next               ; the sides have crossed
    cp DMA_FROM - 1
    jr c,row_short
    inc a
    jr nz,row_dma
    ld a,ixh                    ; 256 columns: a length of 0 would be 64K
    ld (hl),a
    inc l
    ld a,255
row_dma:
    ld b,a
    ld c,DMA
    ld a,0x25                   ; WR0: A to B, the low byte of the length
    out (DMA),a
    out (c),b
    ld a,0xAD                   ; WR4: continuous, the address of B
    out (DMA),a
    out (c),l
    out (c),h
    ld a,0xCF                   ; load
    out (DMA),a
    ld a,0x87                   ; go
    out (DMA),a
row_next:
    ld a,h
    inc h
    cp iyh
    jr nz,row
    ret
row_short:
    cpl
    add a,DMA_FROM - 1
    add a,a
    ld (row_jump + 1),a
    ld a,ixh
row_jump:
    jr row_writes
row_writes:
REPT DMA_FROM - 2
    ld (hl),a
    inc l
ENDR
    ld (hl),a
    jr row_next

; A polygon with a corner outside the view. HL is on the stack.
large:
    pop hl
    push hl                     ; back to its corners
    ld a,(corners)
    ld ixl,a
    add a,a
    add a,a
    ld e,a
    ld d,0
    or a
    sbc hl,de
    push hl
    pop iy                      ; IY: this corner
    ld l,(iy+0)
    ld h,(iy+1)
    ld (first_x),hl
    ld l,(iy+2)
    ld h,(iy+3)
    ld (first_y),hl
    ld hl,0x7F00                ; H the first row, L the last
    ld (span),hl
large_edge:
    ld l,(iy+0)
    ld h,(iy+1)
    ld (x0),hl
    ld l,(iy+2)
    ld h,(iy+3)
    ld (y0),hl
    ld a,ixl
    dec a
    jr nz,large_next
    ld hl,(first_x)
    ld (x1),hl
    ld hl,(first_y)
    jr large_side
large_next:
    ld l,(iy+4)
    ld h,(iy+5)
    ld (x1),hl
    ld l,(iy+6)
    ld h,(iy+7)
large_side:
    ld (y1),hl
    ld de,(y0)
    or a
    sbc hl,de                   ; no corner is far enough to overflow this
    jr z,large_done
    ld a,(side_right / 256) & 0xFF
    jp p,large_down
    ex de,hl                    ; go down it from the other end
    ld hl,0
    or a
    sbc hl,de
    push hl
    ld hl,(x0)
    ld de,(x1)
    ld (x1),hl
    ld (x0),de
    ld hl,(y0)
    ld de,(y1)
    ld (y1),hl
    ld (y0),de
    pop hl
    ld a,(side_left / 256) & 0xFF
large_down:
    ld (side),a
    ld (height),hl
    ld hl,(y1)
    bit 7,h
    jr nz,large_done            ; it is above the view
    ld hl,(y0)
    bit 7,h
    jr nz,large_go
    ld a,h
    or a
    jr nz,large_done
    ld a,l
    cp ROWS
    jr nc,large_done            ; it is below the view
large_go:
    call large_walk
large_done:
    ld de,4
    add iy,de
    dec ixl
    jp nz,large_edge
    ld hl,(span)
    ld a,(_fill_top)
    cp h
    jr c,large_top
    ld a,h
    ld (_fill_top),a
large_top:
    ld a,l
    cp h
    call nc,rows_cut
    pop hl
    jp polygon

; Walks from x0, y0 down to x1, y1 in 16.8, only through the rows of the view.
large_walk:
    ld hl,(x1)
    ld de,(x0)
    or a
    sbc hl,de
    ld a,h
    ld (way),a                  ; its sign
    jp p,large_right
    ex de,hl
    ld hl,0
    or a
    sbc hl,de
large_right:
    ; HL * 256 / height: the whole part in DE, the rest in C
    ld bc,(height)
    ex de,hl
    ld hl,0
    ld a,16
divide_whole:
    sla e
    rl d
    adc hl,hl
    sbc hl,bc
    jr nc,divide_one
    add hl,bc
    jr divide_step
divide_one:
    inc e
divide_step:
    dec a
    jr nz,divide_whole
    push de
    ld de,0x0800                ; D counts, E takes the bits
divide_part:
    add hl,hl
    sla e
    or a
    sbc hl,bc
    jr nc,divide_bit
    add hl,bc
    jr divide_next
divide_bit:
    inc e
divide_next:
    dec d
    jr nz,divide_part
    ld c,e
    pop de                      ; DE.C is the step
    ld a,(way)
    rla
    jr nc,step_ready
    xor a
    sub c
    ld c,a
    ld a,0
    sbc a,e
    ld e,a
    ld a,0
    sbc a,d
    ld d,a
step_ready:
    ld a,c
    ld (step_part),a
    ld (step_whole),de
    ; the last row
    ld hl,(y1)
    ld a,h
    or a
    jr nz,walk_low
    ld a,l
    cp ROWS
    jr c,walk_low_ready
walk_low:
    ld a,ROWS - 1
walk_low_ready:
    ld (last_row),a
    ld hl,span
    cp (hl)
    jr c,walk_low_kept
    ld (hl),a
walk_low_kept:
    ; the first row: 0 when it starts above the view
    ld hl,(y0)
    bit 7,h
    jr nz,walk_above
    ld a,l
    ld (first_row),a
    ld bc,(x0)
    ld a,0x80
    jr walk_start
walk_above:
    ex de,hl
    ld hl,0
    or a
    sbc hl,de                   ; rows above the view
    ; x0.5 + step * HL
    ld bc,(x0)
    ld a,0x80
    ld (at_part),a
    ld (at_whole),bc
    ex de,hl
    ld a,(step_part)
    ld (keep_part),a
    ld hl,(step_whole)
    ld (keep_whole),hl
skip_loop:
    srl d
    rr e
    jr nc,skip_no
    ld a,(at_part)
    ld hl,step_part
    add a,(hl)
    ld (at_part),a
    ld hl,(at_whole)
    ld bc,(step_whole)
    adc hl,bc
    ld (at_whole),hl
skip_no:
    ld a,d
    or e
    jr z,skip_done
    ld hl,step_part
    sla (hl)
    ld hl,(step_whole)
    adc hl,hl
    ld (step_whole),hl
    jr skip_loop
skip_done:
    xor a
    ld (first_row),a
    ld hl,(keep_whole)          ; the step was doubled on the way
    ld (step_whole),hl
    ld a,(keep_part)
    ld (step_part),a
    ld bc,(at_whole)
    ld a,(at_part)
walk_start:
    ld (at_part),a
    ld hl,span + 1
    ld a,(first_row)
    cp (hl)
    jr nc,walk_top_kept
    ld (hl),a
walk_top_kept:
    ld e,a                      ; E: the row
    ld a,(last_row)
    sub e
    inc a
    ld d,a                      ; D: rows to do
    push de
    exx
    pop hl
    ld a,(side)
    ld b,h
    ld h,a                      ; HL': the table, B': rows
    ld a,b
    exx
    ld h,b
    ld l,c                      ; HL: x
    ld b,a
    ld a,(at_part)
    ld c,a
    ld de,(step_whole)
    ld a,(step_part)
    ld (walk_part + 1),a
    ld a,(side)
    cp (side_left / 256) & 0xFF
    jr z,walk_left
walk_right:                     ; left of the view: 0, an empty row
    ld a,h
    or a
    ld a,l
    jr z,walk_right_put
    ld a,255
    bit 7,h
    jr z,walk_right_put
    xor a
walk_right_put:
    exx
    ld (hl),a
    inc l
    exx
    ld a,(walk_part + 1)
    add a,c
    ld c,a
    adc hl,de
    djnz walk_right
    ret
walk_left:                      ; right of the view: 255, an empty row
    ld a,h
    or a
    ld a,l
    jr z,walk_left_put
    ld a,255
    bit 7,h
    jr z,walk_left_put
    xor a
walk_left_put:
    exx
    ld (hl),a
    inc l
    exx
walk_part:
    ld a,0
    add a,c
    ld c,a
    adc hl,de
    djnz walk_left
    ret

; As rows, for a table that was cut at the sides of the view.
rows_cut:
    ld a,l
    ld iyh,a
    ld a,(colour)
    ld ixh,a
cut_row:
    ld d,(side_left / 256) & 0xFF
    ld e,h
    ld a,(de)
    ld l,a
    inc a
    jr z,cut_next
    inc d
    ld a,(de)
    or a
    jr z,cut_next
    sub l
    jr c,cut_next
    inc a
    ld b,a
    jr nz,cut_go
    ld a,ixh
    ld (hl),a
    inc l
    ld b,255
cut_go:
    ld c,DMA
    ld a,0x25
    out (DMA),a
    out (c),b
    ld a,0xAD
    out (DMA),a
    out (c),l
    out (c),h
    ld a,0xCF
    out (DMA),a
    ld a,0x87
    out (DMA),a
cut_next:
    ld a,h
    inc h
    cp iyh
    jr nz,cut_row
    ret

; Lines from corner to corner. HL is the first, B the count with bit 7, C the colour.
row_of_lines:
    and 0x7F
    ld ixl,a
    ld a,c
    ld (line_colour + 1),a
    xor a
    ld (_fill_top),a            ; lines are few: they count as high up
line_next:
    dec ixl
    jp z,line_end
    push hl
    ld c,(hl)
    inc hl
    ld b,(hl)
    inc hl                      ; BC: x
    ld e,(hl)
    inc hl
    ld d,(hl)
    inc hl                      ; DE: y
    ld (line_x),bc
    ld (line_y),de
    ld a,(hl)
    inc hl
    push hl
    ld h,(hl)
    ld l,a
    or a
    sbc hl,bc
    ld a,0x23                   ; inc hl
    call line_way
    ld (line_step_x),a
    ld (line_dx),hl
    pop hl
    inc hl
    ld a,(hl)
    inc hl
    ld h,(hl)
    ld l,a
    or a
    sbc hl,de
    ld a,0x13                   ; inc de
    call line_way
    ld (line_step_y),a
    ex de,hl                    ; DE: the way in y
    ld hl,(line_dx)
    or a
    sbc hl,de
    jr c,line_steep
    ld hl,(line_dx)             ; along x, DE is the short way
    ld a,(line_step_x)
    ld (line_long),a
    ld a,(line_step_y)
    jr line_go
line_steep:
    ld hl,(line_dx)
    ex de,hl
    ld a,(line_step_y)
    ld (line_long),a
    ld a,(line_step_x)
line_go:
    ld (line_short),a
    ld b,h                      ; BC the long way, DE the short one
    ld c,l
    srl h
    rr l                        ; HL the error
    ld iy,1
    add iy,bc
    exx
    ld hl,(line_x)
    ld de,(line_y)
line_loop:
    ld a,h
    or d
    jr nz,line_hidden
    bit 7,e
    jr nz,line_hidden
    ld h,e
line_colour:
    ld (hl),0
    ld h,a
line_hidden:
line_long:
    inc hl
    exx
    or a
    sbc hl,de
    jr nc,line_same
    add hl,bc
    exx
line_short:
    inc de
    exx
line_same:
    exx
    dec iy
    ld a,iyh
    or iyl
    jr nz,line_loop
    pop hl
    ld de,4
    add hl,de
    jp line_next
line_end:
    ld de,4
    add hl,de
    jp polygon

; HL a way, A the step for it: gives its size, and the step back when it is below 0.
line_way:
    bit 7,h
    ret z
    add a,8                     ; dec in the place of inc
    push de
    ex de,hl
    ld hl,0
    or a
    sbc hl,de
    pop de
    ret

; void bars_fill(void): full rows from _bar_row down, in the colours of _bars: a
; colour and a number of rows, until a number of 0. Colour 255 leaves its rows.
_bars_fill:
    ld hl,bar_fixed
    ld bc,(bar_fixed_end - bar_fixed) * 256 + DMA
    otir
    ld hl,_bars
    ld a,(_bar_row)
    ld d,a                      ; D: the row
bar:
    ld a,(hl)
    ld (colour),a
    inc hl
    ld b,(hl)
    inc hl
    ld a,b
    or a
    ret z
    ld a,(colour)
    inc a
    jr nz,bar_part
    ld a,d                      ; 255: rows to leave as they are
    add a,b
    ld d,a
    jr bar
bar_part:                       ; at most 16 rows at once, so that an interrupt can come in
    ld e,16
    ld a,b
    cp e
    jr nc,bar_go
    ld e,b
bar_go:
    ld c,DMA
    ld a,0x65                   ; WR0: both bytes of the length
    out (DMA),a
    xor a
    out (DMA),a
    out (c),e
    ld a,0xAD
    out (DMA),a
    xor a
    out (DMA),a
    out (c),d
    ld a,0xCF
    out (DMA),a
    ld a,0x87
    out (DMA),a
    ld a,d
    add a,e
    ld d,a
    ld a,b
    sub e
    ld b,a
    jr nz,bar_part
    jr bar

bar_fixed:
    defb 0x83, 0x7D
    defw colour
    defw 256
    defb 0x64, 0x02, 0x50, 0x02, 0x82
bar_fixed_end:

; void hills_copy(void): rows of the picture of the mountains to the view.
; _hills_from: the address of the first row, _hills_to: the first row on the
; screen, _hills_rows: how many, _hills_x: the column of the picture at the left.
_hills_copy:
    ld hl,hills_fixed
    ld bc,(hills_fixed_end - hills_fixed) * 256 + DMA
    otir
    ld a,(_hills_rows)
    ld b,a
    ld hl,(_hills_from)
    ld a,(_hills_x)
    ld l,a
    ld a,(_hills_to)
    ld d,a
    ld e,0
hills_row:
    ld a,l
    neg                         ; to the end of the row, 0 is all 256
    push bc
    ld b,a
    ld c,DMA
    ld a,0x7D                   ; from HL to DE, B bytes
    out (DMA),a
    out (c),l
    out (c),h
    out (c),b
    ld a,b
    sub 1
    sbc a,a
    and 1
    out (DMA),a
    ld a,0xAD
    out (DMA),a
    out (c),e
    out (c),d
    ld a,0xCF
    out (DMA),a
    ld a,0x87
    out (DMA),a
    ld a,l
    or a
    jr z,hills_next
    ld a,0x7D                   ; and the start of the row after it
    out (DMA),a
    xor a
    out (DMA),a
    out (c),h
    out (c),l
    out (DMA),a
    ld a,0xAD
    out (DMA),a
    out (c),b
    out (c),d
    ld a,0xCF
    out (DMA),a
    ld a,0x87
    out (DMA),a
hills_next:
    inc h
    inc d
    pop bc
    djnz hills_row
    ret

hills_fixed:
    defb 0x83
    defb 0x54, 0x02             ; WR1: A is memory, counts up
    defb 0x50, 0x02
    defb 0x82
hills_fixed_end:

; void hills_tilt(void): the mountains along a horizon that leans, by columns.
; _tilt_row: the row of the top of the picture at column 0, in 8.8.
; _tilt_step: what it changes for each column. _hills_x as above. _hills_from:
; where the page is with the picture turned, 32 bytes for each column.
; _hills_top: the first row of each column that is not sky.
; No row may be below 95 and none is drawn above 0. Keeps IX and IY.
_hills_tilt:
    ld hl,(_tilt_row)
    ld de,(_tilt_step)
    exx
    ld c,0                      ; the column of the screen
tilt_next:
    ld a,(_hills_x)
    add a,c
    ld l,a
    ld h,(_hills_top / 256) & 0xFF
    ld b,(hl)                   ; B: rows of the picture to leave out
    exx
    ld a,h
    add hl,de
    exx
    add a,b                     ; the first row on the screen
    jp p,tilt_seen
    neg
    add a,b                     ; leave out those above the screen too
    ld b,a
    xor a
tilt_seen:
    ld d,l                      ; the column of the picture
    ld h,a
    ld a,b
    cp 32
    jr nc,tilt_hidden
    add a,a
    ld (tilt_jump + 1),a
    ld e,32
    mul d,e
    ld a,(_hills_from + 1)
    add a,d
    ld d,h
    ld h,a
    ld a,e
    add a,b
    ld l,a
    ld e,c
tilt_jump:
    jr tilt_rows
tilt_rows:
REPT 32
    ldws
ENDR
tilt_hidden:
    inc c
    jp nz,tilt_next
    ret

_tilt_row:      defw 0
_tilt_step:     defw 0
_fill_top:      defb 0                  ; the highest row that a polygon has touched
_bar_row:       defb 0
_bars:          defs 24
_hills_from:    defw 0
_hills_to:      defb 0
_hills_rows:    defb 0
_hills_x:       defb 0
colour:         defb 0
corners:        defb 0
span:           defw 0
first_x:        defw 0
first_y:        defw 0
x0:             defw 0
y0:             defw 0
x1:             defw 0
y1:             defw 0
side:           defb 0
height:         defw 0
way:            defb 0
step_part:      defb 0
step_whole:     defw 0
keep_part:      defb 0
keep_whole:     defw 0
at_part:        defb 0
at_whole:       defw 0
first_row:      defb 0
last_row:       defb 0
line_x:         defw 0
line_y:         defw 0
line_dx:        defw 0
line_step_x:    defb 0
line_step_y:    defb 0
