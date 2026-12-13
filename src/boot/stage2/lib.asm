bits 16

;------------------------------------------------------
; print_string : SI = 文字列のアドレス（0終端）
;------------------------------------------------------
print_string_16:
    pusha               ; 呼び出し元のレジスタを保護
    cld                 ; 文字列操作を前方（アドレス増加）に
.next:
    lodsb               ; AL = [DS:SI], SI++ （1文字取得）
    or al, al           ; 終端文字（0）か？
    jz .done            ; 0なら終了
    call putc_16           ; 1文字出力
    jmp .next
.done:
    popa                ; レジスタを復帰
    ret

;------------------------------------------------------
; putc : AL = 出力する文字
; 破壊するレジスタ: AX, BX, DI （呼び出し側で保護済み）
;------------------------------------------------------
putc_16:
    ; 特殊文字のチェック
    cmp al, 0x0A        ; 改行（'\n'）か？
    je  .newline
    cmp al, 0x0D        ; 復帰（'\r'）か？
    je  .cr

    ; --- 通常文字の描画処理 ---
    
    ; 1. カーソルY位置からオフセット計算 (Y * 80)
    movzx di, byte [cursor_y]
    imul  di, 80        ; DI = Y * 80

    ; 2. カーソルX位置を加算 (DI = Y * 80 + X)
    movzx bx, byte [cursor_x]
    add   di, bx

    ; 3. バイトオフセットに変換 (* 2) (文字+属性のペア)
    shl   di, 1

    ; 4. VRAMに描画
    mov   ah, 0x0F      ; 属性: 白文字 / 黒背景
    
    push  es            ; ESを退避
    mov   bx, 0xB800    ; テキストVRAMのセグメント
    mov   es, bx        ; ES = 0xB800
    mov   [es:di], ax   ; VRAMの [ES:DI] に AX (属性+文字) を書き込み
    pop   es            ; ESを復帰

    ; 5. カーソルXを進める
    inc   byte [cursor_x]
    ret

.cr:
    ; キャリッジリターン: X座標を0に
    mov byte [cursor_x], 0
    ret

.newline:
    ; 改行: X座標を0に、Y座標を+1
    mov byte [cursor_x], 0
    inc byte [cursor_y]
    ret

bits 32

;------------------------------------------------------
; print_string_32 : ESI = 文字列のアドレス（0終端）
;------------------------------------------------------
print_string_32:
    pushad
    cld
.next:
    lodsb                   ; AL = [DS:ESI], ESI++
    or    al, al
    jz    .done
    call  putc_32
    jmp   .next
.done:
    popad
    ret

;------------------------------------------------------
; putc_32 : AL = 出力する文字
; 破壊: EAX, EBX, EDI（pushad で保護済み）
;------------------------------------------------------
putc_32:
    cmp   al, 0x0A          ; '\n'
    je    .newline
    cmp   al, 0x0D          ; '\r'
    je    .cr

    ; --- VRAMオフセット = (y*80 + x)*2 ---
    movzx edi, byte [cursor_y]
    imul  edi, edi, 80
    movzx ebx, byte [cursor_x]
    add   edi, ebx
    shl   edi, 1

    ; --- 描画（リニアアドレス 0xB8000）---
    mov   ah, 0x0F          ; 白字/黒地
    mov   [0xB8000 + edi], ax

    inc   byte [cursor_x]
    ret

.cr:
    mov   byte [cursor_x], 0
    ret

.newline:
    mov   byte [cursor_x], 0
    inc   byte [cursor_y]
    ret

;------------------------------------------------------
; データ領域
;------------------------------------------------------
cursor_x db 0
cursor_y db 0