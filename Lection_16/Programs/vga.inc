; vga.inc — вывод в текстовый видеобуфер VGA (80x25, адрес B8000h).
; Соглашение внутри ядра: аргументы — в регистрах, каждая подпрограмма
; сохраняет все регистры, кроме тех, через которые возвращает результат.

VGA_W = 80
VGA_H = 25
VGA   = 0B8000h

; set_cursor: аппаратный курсор в позицию row*80+col (порты 3D4h/3D5h)
set_cursor:
        push    eax
        push    ecx
        push    edx
        mov     ecx, [row]
        imul    ecx, VGA_W
        add     ecx, [col]
        mov     dx, 3D4h
        mov     al, 0Fh                 ; регистр 0Fh — младший байт позиции
        out     dx, al
        inc     dx
        mov     al, cl
        out     dx, al
        dec     dx
        mov     al, 0Eh                 ; регистр 0Eh — старший байт позиции
        out     dx, al
        inc     dx
        mov     al, ch
        out     dx, al
        pop     edx
        pop     ecx
        pop     eax
        ret

; blank: ax = пробел текущим цветом
blank:
        mov     ah, [color]
        mov     al, ' '
        ret

; clear: очистить экран, курсор в левый верхний угол
clear:
        push    eax
        push    ecx
        push    edi
        call    blank
        mov     edi, VGA
        mov     ecx, VGA_W * VGA_H
        rep stosw
        mov     dword [row], 0
        mov     dword [col], 0
        call    set_cursor
        pop     edi
        pop     ecx
        pop     eax
        ret

; scroll: сдвинуть экран на строку вверх
scroll:
        push    eax
        push    ecx
        push    esi
        push    edi
        mov     esi, VGA + VGA_W * 2
        mov     edi, VGA
        mov     ecx, VGA_W * (VGA_H - 1)
        rep movsw
        call    blank
        mov     ecx, VGA_W
        rep stosw
        mov     dword [row], VGA_H - 1
        pop     edi
        pop     esi
        pop     ecx
        pop     eax
        ret

; cell: edi = адрес ячейки (row, col)
cell:
        mov     edi, [row]
        imul    edi, VGA_W
        add     edi, [col]
        lea     edi, [VGA + edi*2]
        ret

; putc: al = символ; обрабатывает 10 (перевод строки), 8 (забой), 9 (табуляция)
putc:
        push    eax
        push    edi
        cmp     al, 10
        je      .nl
        cmp     al, 8
        je      .bs
        cmp     al, 9
        je      .tab
        call    cell
        mov     ah, [color]
        mov     [edi], ax
        inc     dword [col]
        cmp     dword [col], VGA_W
        jb      .cur
.nl:    mov     dword [col], 0
        inc     dword [row]
        jmp     .chk
.tab:   mov     eax, [col]
        add     eax, 8
        and     eax, not 7              ; следующая позиция, кратная 8
        mov     [col], eax
        cmp     eax, VGA_W
        jae     .nl
        jmp     .cur
.bs:    cmp     dword [col], 0
        je      .cur
        dec     dword [col]
        call    cell
        call    blank
        mov     [edi], ax
        jmp     .cur
.chk:   cmp     dword [row], VGA_H
        jb      .cur
        call    scroll
.cur:   call    set_cursor
        pop     edi
        pop     eax
        ret

; puts: esi = строка с нулём в конце
puts:
        push    eax
        push    esi
.next:  lodsb
        test    al, al
        jz      .done
        call    putc
        jmp     .next
.done:  pop     esi
        pop     eax
        ret

; put_uint: eax = число, ecx = основание (2..16)
put_uint:
        push    eax
        push    ebx
        push    edx
        xor     ebx, ebx                ; число цифр в стеке
.div:   xor     edx, edx
        div     ecx
        push    edx
        inc     ebx
        test    eax, eax
        jnz     .div
.out:   pop     edx
        mov     al, [hexdig + edx]
        call    putc
        dec     ebx
        jnz     .out
        pop     edx
        pop     ebx
        pop     eax
        ret

; put_hex8: eax = число, печатается как 8 шестнадцатеричных цифр
put_hex8:
        push    eax
        push    ecx
        push    edx
        mov     edx, eax
        mov     ecx, 8
.dig:   rol     edx, 4                  ; старшая тетрада — в младшие биты
        mov     eax, edx
        and     eax, 0Fh
        mov     al, [hexdig + eax]
        call    putc
        dec     ecx
        jnz     .dig
        pop     edx
        pop     ecx
        pop     eax
        ret

row     dd 0
col     dd 0
color   db 07h                          ; светло-серый на чёрном
hexdig  db '0123456789ABCDEF'
