
; crt0.s - NES startup and interrupt handlers

.export   RESET, NMI, IRQ
.import   _main
.importzp _nmi_ready, _scroll_x, _scroll_y, _ppu_ctl0, _ppu_ctl1

; OAM shadow buffer at $0200
.segment "OAM"
oam_buf: .res 256

.segment "HEADER"
    .byte $4E,$45,$53,$1A   ; "NES" magic
    .byte 1                  ; 1x 16KB PRG ROM bank
    .byte 1                  ; 1x 8KB CHR ROM bank
    .byte $01                ; mapper 0, vertical mirroring
    .byte $00
    .byte $00,$00,$00,$00,$00,$00,$00,$00

.segment "STARTUP"

RESET:
    sei
    cld
    ldx #$40
    stx $4017
    ldx #$FF
    txs
    inx                 ; X = 0
    stx $2000
    stx $2001
    stx $4010

vblwait1:
    bit $2002
    bpl vblwait1

    txa
clrmem:
    sta $000,x
    sta $100,x
    sta $200,x
    sta $300,x
    sta $400,x
    sta $500,x
    sta $600,x
    sta $700,x
    inx
    bne clrmem

vblwait2:
    bit $2002
    bpl vblwait2

    jsr _main

forever:
    jmp forever

NMI:
    pha
    txa
    pha
    tya
    pha

    lda _nmi_ready
    beq @done

    ; Sprite DMA
    lda #$00
    sta $2003
    lda #$02
    sta $4014

    ; Reset scroll
    lda _ppu_ctl0
    sta $2000
    lda _ppu_ctl1
    sta $2001
    lda _scroll_x
    sta $2005
    lda _scroll_y
    sta $2005

    lda #$00
    sta _nmi_ready

@done:
    pla
    tay
    pla
    tax
    pla
    rti

IRQ:
    rti

.segment "VECTORS"
    .word NMI
    .word RESET
    .word IRQ
