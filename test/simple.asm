; Simple test program for EMU64
; Tests basic load/store and arithmetic

* = $1000

start
    lda #$42        ; Load 0x42 into A
    sta result      ; Store to memory

    ldx #$10        ; Load 0x10 into X
    ldy #$20        ; Load 0x20 into Y

    ; Test arithmetic
    clc
    adc #$08        ; A = 0x42 + 0x08 = 0x4A

    ; Test compare
    cmp #$4A        ; Should set Z flag
    bne fail

    ; Test indexed addressing
    ldx #$00
    lda data,x      ; Should load $AA
    cmp #$AA
    bne fail

    inx
    lda data,x      ; Should load $BB
    cmp #$BB
    bne fail

    ; Success - store marker
    lda #$FF
    sta success_flag
    brk             ; Stop execution

fail
    lda #$00
    sta success_flag
    brk

; Data
result
    !byte $00

success_flag
    !byte $00

data
    !byte $AA, $BB, $CC
