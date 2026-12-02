
; Mode 13 support is in development.
vga_mode13_init:
    cld

    mov dx, 0x3C2          ; MOR
    mov al, 0x63           ; Mode 13 uses 0x63.
    out dx, al

    mov dx, 0x3C4          ; Sequencer (4 registers)
    mov si, mode13_seq_data
    mov cx, 4
    call vga_write_regs


    mov dx, 0x3D4 ; Clear bit 7 at index 0x11 to disable write protection.
    mov al, 0x11
    out dx, al
    inc dx
    in al, dx
    and al, 0x7F
    out dx, al
    dec dx
    
    mov dx, 0x3D4          ; CRTC (24 registers)
    mov si, mode13_crtc_data
    mov cx, 24
    call vga_write_regs

    mov dx, 0x3CE          ; Graphics Controller (9 registers)
    mov si, mode13_grap_data
    mov cx, 9
    call vga_write_regs

    mov si, mode13_attr_data ; Attribute Controller (20 registers)
    mov cx, 20
    call vga_attr_write

    call set_palette
    
    mov dx, 0x3C0
    mov al, 0x20
    out dx, al        ; Enable video output on the Attribute Controller.
    
    ;;;;;;;;;;;;;;;
mov dx, 0x3C4
mov ax, 0x0F02      ; SR02: Enable writes to all planes (conventional setting, effectively ignored with Chain 4).
out dx, ax
mov ax, 0x0E04      ; SR04: Chain4 = 1, Extended Mem = 1
out dx, ax

mov dx, 0x3CE
mov ax, 0x0005      ; GC05: Write Mode 2
out dx, ax
mov ax, 0x0506      ; GC06: Map A0000, Chain4 = 1
out dx, ax
mov ax, 0x0F08      ; GC08: Enable all bits in the bit mask so writes can also clear pixels.
out dx, ax
    ;;;;;;;;;;;;;;;;
    
    ret

vga_mode3_init:
    cld ; Clear the direction flag for forward string operations.
     
    ;======================================================================
    ; Set the Miscellaneous Output Register (MOR).
    ;======================================================================
    mov dx, 0x3C2
    mov al, 0x67
    out dx, al

    ;======================================================================
    ; Configure the Sequencer.
    ;======================================================================
    mov dx, 0x3C4
    mov si, mode3_seq_data
    mov cx, 5
    call vga_write_regs
    
    ;======================================================================
    ; Configure the CRTC.
    ;======================================================================
    mov dx, 0x3D4 ; Clear bit 7 at index 0x11 to disable write protection.
    mov al, 0x11
    out dx, al
    inc dx
    in al, dx
    and al, 0x7F
    out dx, al
    dec dx
    
    mov si, mode3_crtc_data
    mov cx, 25      ; 25 registers, through index 0x18
    call vga_write_regs

    ;======================================================================
    ; Configure the Graphics Controller.
    ;======================================================================
    mov dx, 0x3CE
    mov si, mode3_grap_data
    mov cx, 9
    call vga_write_regs
    
    ;======================================================================
    ; Configure the Attribute Controller.
    ;======================================================================  
    mov si, mode3_attr_data
    call vga_attr_write
    
    ;======================================================================
    ; Set the palette, map plane 2, load the font, then restore the text-mode mapping.
    ;======================================================================
    call set_palette
    call vga_plane2_font_open
    call register_char
    call vga_restore_textplane
    
    ;====================================================================== 
    ; Enable video output.
    ;====================================================================== 
    mov dx, 0x3C0 
    mov al, 0x20
    out dx, al
    
    ret

;======================================================================
; Set the palette.
;======================================================================

set_palette:
    mov dx, 0x03C8      ; DAC Address Write Mode Register
    mov al, 0           ; Start at index 0.
    out dx, al

    mov dx, 0x03C9      ; DAC Data Register
    mov si, palette    ; Load the data address into SI.
    mov cx, 64 * 3      ; 64 colors * 3 RGB bytes = 192 bytes

set_palette_loop:
    lodsb               ; Load one byte from [DS:SI] into AL and advance SI.
    out dx, al          ; Write to port 0x03C9.
    loop set_palette_loop
    
    ret
    

;------------------------------------------------------------
; Generic VGA register write routine
; DX = index port (data port is DX+1)
; DS:SI = data table
; CX = entry count
; Clobbers AL, SI, CX, and BL. Restores DX.
;------------------------------------------------------------
vga_write_regs:
    push dx             ; Save DX.
    xor bl, bl          ; Register index
.wr_loop:
    mov al, bl
    out dx, al
    inc dx
    lodsb               ; AL ← [DS:SI] SI++
    out dx, al

    dec dx              ; Return to the index port.
    inc bl
    loop .wr_loop

    pop dx              ; Restore DX.
    ret


;======================================================================
; Load the font.
;======================================================================
register_char:
    mov ax, cs
    mov ds, ax
    mov ax, 0xA000
    mov es, ax

    mov di, 0                   ; Start offset for writing 'A'.
    mov si, font_8x16           ; Start of the font data in memory.
    mov cx, 256                   ; 256 character slots

.loop_copy:
    push cx                     ; Save the outer loop counter.
    
    ; --- Copy 16 bytes of font data for one glyph ---
    mov cx, 16
    rep movsb                   ; Copy 16 bytes from DS:SI to ES:DI.
                                ; SI now points to the next glyph, and DI has advanced by 16 bytes.

    ; --- Each glyph slot occupies 32 bytes. An 8×16 glyph uses 16 bytes, so skip the remaining 16. ---
    ; DI has advanced by 16 bytes. Skip the next 16 bytes.
    add di, 16                  
    
    pop cx                      ; Restore the loop counter.
    loop .loop_copy             ; Repeat for the remaining glyphs.
    
    ret

;======================================================================
; Attribute Controller
;======================================================================
vga_attr_write:
    ; Read port 0x3DA to reset the flip-flop.
    mov dx, 0x3DA
    in al, dx
    
    mov dx, 0x3C0
    mov cx, 21      ; Palette (16 registers), plus Mode Control and others (5 registers)
    xor bl, bl
.attr_loop:
    mov al, bl
    out dx, al      ; Write the index.
    lodsb
    out dx, al      ; Write the data.
    inc bl
    loop .attr_loop

    ret


;======================================================================
; Change the VRAM mapping to access font RAM.
;======================================================================
vga_plane2_font_open:
    mov dx, 0x3C4
    mov ax, 0x0402      ; Sequencer index 2: Enable writes to plane 2.
    out dx, ax
    mov ax, 0x0704      ; Sequencer index 4: Sequential access (disable Chain 4).
    out dx, ax

    mov dx, 0x3CE
    mov ax, 0x0004      ; Graphics Index 4: Read Plane 2
    out dx, ax
    mov ax, 0x0005      ; Graphics Index 5: Write Mode 0
    out dx, ax
    mov ax, 0x0406      ; Graphics Index 6: Map to 0xA0000 (64KB)
    out dx, ax
    ret
    
;======================================================================
; Restore the text-mode mapping after loading the font.
;======================================================================
vga_restore_textplane:
    mov dx, 0x3C4
    mov ax, 0x0302      ; Sequencer index 2: Enable writes to planes 0 and 1.
    out dx, ax
    mov ax, 0x0304      ; Sequencer index 4: Odd/even mode
    out dx, ax

    mov dx, 0x3CE
    mov ax, 0x1005      ; Graphics Controller index 5: Odd/even mode
    out dx, ax
    mov ax, 0x0E06      ; Graphics Index 6: Map to 0xB8000
    out dx, ax    

    ret

; Data from a QEMU VGA register dump after initialization, except for cursor registers CRTC 0x0E and 0x0F.
mode3_seq_data  db 0x03, 0x00, 0x03, 0x00, 0x02
    
mode3_crtc_data db 0x5F, 0x4F, 0x50, 0x82, 0x55, 0x81, 0xBF, 0x1F, \
                 0x00, 0x4F, 0x0D, 0x0E, 0x00, 0x00, 0x00, 0x00, \
                 0x9C, 0x8E, 0x8F, 0x28, 0x0F, 0x96, 0xB9, 0xA3, 0xFF

mode3_grap_data db 0x00, 0x00, 0x00, 0x00, 0x00, 0x10, 0x0E, 0x0F, 0xFF

mode3_attr_data db 0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x14, 0x07, \
                 0x38, 0x09, 0x3A, 0x0B, 0x3C, 0x0D, 0x3E, 0x0F, \
                 0x0C, 0x01, 0x0F, 0x13, 0x00
                 
mode13_seq_data  db 0x01, 0x0F, 0x00, 0x0E

mode13_crtc_data db 0x5F, 0x4F, 0x50, 0x82, 0x54, 0x80, 0xBF, 0x1F, \
                 0x00, 0x41, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, \
                 0x9C, 0x8E, 0x8F, 0x28, 0x40, 0x96, 0xB9, 0xA3

mode13_grap_data db 0x00, 0x00, 0x00, 0x00, 0x00, 0x40, 0x05, 0x0F, 0xFF

mode13_attr_data db 0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, \
                 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F, \
                 0x41, 0x00, 0x0F, 0x00
                               
palette:
    ; Store eight colors (24 bytes) per line.
    db 0x00,0x00,0x00, 0x00,0x00,0x2a, 0x00,0x2a,0x00, 0x00,0x2a,0x2a, 0x2a,0x00,0x00, 0x2a,0x00,0x2a, 0x2a,0x2a,0x00, 0x2a,0x2a,0x2a
    db 0x00,0x00,0x15, 0x00,0x00,0x3f, 0x00,0x2a,0x15, 0x00,0x2a,0x3f, 0x2a,0x00,0x15, 0x2a,0x00,0x3f, 0x2a,0x2a,0x15, 0x2a,0x2a,0x3f
    db 0x00,0x15,0x00, 0x00,0x15,0x2a, 0x00,0x3f,0x00, 0x00,0x3f,0x2a, 0x2a,0x15,0x00, 0x2a,0x15,0x2a, 0x2a,0x3f,0x00, 0x2a,0x3f,0x2a
    db 0x00,0x15,0x15, 0x00,0x15,0x3f, 0x00,0x3f,0x15, 0x00,0x3f,0x3f, 0x2a,0x15,0x15, 0x2a,0x15,0x3f, 0x2a,0x3f,0x15, 0x2a,0x3f,0x3f
    db 0x15,0x00,0x00, 0x15,0x00,0x2a, 0x15,0x2a,0x00, 0x15,0x2a,0x2a, 0x3f,0x00,0x00, 0x3f,0x00,0x2a, 0x3f,0x2a,0x00, 0x3f,0x2a,0x2a
    db 0x15,0x00,0x15, 0x15,0x00,0x3f, 0x15,0x2a,0x15, 0x15,0x2a,0x3f, 0x3f,0x00,0x15, 0x3f,0x00,0x3f, 0x3f,0x2a,0x15, 0x3f,0x2a,0x3f
    db 0x15,0x15,0x00, 0x15,0x15,0x2a, 0x15,0x3f,0x00, 0x15,0x3f,0x2a, 0x3f,0x15,0x00, 0x3f,0x15,0x2a, 0x3f,0x3f,0x00, 0x3f,0x3f,0x2a
    db 0x15,0x15,0x15, 0x15,0x15,0x3f, 0x15,0x3f,0x15, 0x15,0x3f,0x3f, 0x3f,0x15,0x15, 0x3f,0x15,0x3f, 0x3f,0x3f,0x15, 0x3f,0x3f,0x3f
    
    

