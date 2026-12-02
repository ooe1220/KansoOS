; Reference: IBM BIOS

cpupost:
;------------------------------
; Test the FLAGS register.
;------------------------------
	cli           ; Disable interrupts.
	mov ah,0xd5   ; AH=11010101 sets SF, ZF, AF, PF, and CF.
	sahf          ; flags←AH
	
	; Verify CF, ZF, PF, and SF.
	jnc error1    ; CF!=1→ERR
	jnz error1    ; ZF!=1→ERR
	jnp error1    ; PF!=1→ERR
	jns error1    ; SF!=1→ERR
	
	; Verify AF (there is no conditional jump for AF).
	lahf          ; AH←flags
	mov cl,5
	shr ah,cl     ; Shift AH = 110`1`0101b right five times. The shifted-out bit becomes CF, so CF reflects AF.
	jnc error1    ; CF(AF)!=1→ERR
	
	; Verify OF (SAHF only sets the low eight bits of FLAGS and cannot set OF at bit 11 directly).
	mov al, 0x40  ; AL=01000000b
	shl al, 1     ; Shift 01000000b (+64) left by one to get 10000000b (-128). Signed overflow sets OF=1.
	jno error1
	
	; Repeat the FLAGS test with the flags cleared.
	xor ah, ah
	sahf          ; Clear all eight low bits of FLAGS.
	jbe error1    ; CF==1 or ZF==1→ERR
	js error1     ; SF==1→ERR
	jp error1     ; PF==1→ERR
	
	; Verify AF.
	lahf
	mov cl,5
	shr ah,cl
	jc error1     ; CF==1→ERR
	
	; Verify OF.
	shl ah,1
	jo error1     ;  OF==1→ERR
	
;------------------------------
; Test the general-purpose and segment registers.
;------------------------------
	mov ax, 0xffff
	stc             ; Set CF=1.
c8:
	mov ds, ax
	mov bx, ds
	mov es, bx
	mov cx, es
	mov ss, cx
	mov dx, ss
	mov sp, dx
	mov bp, sp
	mov si, bp
	mov di, si
	
	jnc c9         ; Use CF to distinguish the first (FFFF) and second (0000) passes. Exit after both.
	xor ax, di
	jnz error1     ; If AX (0xFFFF) differs from DI (0xFFFF), at least one register failed the test.
	clc            ; Clear CF to 0.
	jmp c8         ; Repeat the test with 0x0000 (XOR set AX to 0x0000).

c9:
	xor ax, di     ; Check whether AX (0x0000) equals DI (0x0000).
	jz c10         ; Continue to the next test.
	
error1: 
	mov ax, 0xB800
	mov es, ax
	mov di, 0x0F9C ; Two character positions from the end of VRAM
	mov ah, 0x0C ; Red
	mov al, 'E'
	mov [es:di], ax
	add di,2
	mov al, 'R'
	mov [es:di], ax
	add di,2
	hlt        ; Halt the CPU.

c10: 
	ret
