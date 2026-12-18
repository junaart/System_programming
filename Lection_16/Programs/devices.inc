; devices.inc — контроллеры прерываний 8259A, таймер 8253/8254, клавиатура.

TIMER_HZ = 100
LINE_MAX = 64

; pic_remap: IRQ0–7 -> векторы 32–39, IRQ8–15 -> 40–47
pic_remap:
        outb    20h, 11h                ; ICW1: инициализация, будет ICW4
        io_wait
        outb    0A0h, 11h
        io_wait
        outb    21h, 32                 ; ICW2: базовые векторы
        io_wait
        outb    0A1h, 40
        io_wait
        outb    21h, 04h                ; ICW3: ведомый подключён к IRQ2
        io_wait
        outb    0A1h, 02h
        io_wait
        outb    21h, 01h                ; ICW4: режим 8086
        io_wait
        outb    0A1h, 01h
        io_wait
        outb    21h, 0FCh               ; маски: разрешены IRQ0 (таймер) и IRQ1 (клавиатура)
        outb    0A1h, 0FFh
        ret

; pit_init: канал 0 таймера — TIMER_HZ прерываний в секунду
pit_init:
        outb    43h, 36h                ; канал 0, младший+старший байт, режим 3
        outb    40h, (1193182 / TIMER_HZ) and 0FFh
        outb    40h, (1193182 / TIMER_HZ) shr 8
        ret

; irq_handler: eax = номер вектора 32..47
irq_handler:
        cmp     eax, 32
        jne     .kbd
        inc     dword [ticks]
        jmp     .eoi
.kbd:   cmp     eax, 33
        jne     .eoi
        call    keyboard
.eoi:   cmp     eax, 40
        jb      .master
        outb    0A0h, 20h               ; EOI ведомому контроллеру
.master:
        outb    20h, 20h                ; EOI ведущему контроллеру
        ret

; ---------- Клавиатура: скан-коды набора 1 ----------
ST_SHIFT = 1
ST_CAPS  = 2

; keyboard: прочитать скан-код, учесть Shift и CapsLock, пополнить строку ввода
keyboard:
        push    eax
        push    ebx
        in      al, 60h
        movzx   ebx, al
        and     bl, 7Fh                 ; код клавиши без признака отпускания
        cmp     bl, 2Ah                 ; левый Shift
        je      .shift
        cmp     bl, 36h                 ; правый Shift
        je      .shift
        test    al, 80h                 ; остальные отпускания не интересны
        jnz     .ret
        cmp     bl, 3Ah                 ; CapsLock: переключение при нажатии
        jne     .key
        xor     byte [kbd_state], ST_CAPS
        jmp     .ret
.shift: test    al, 80h
        jnz     .up
        or      byte [kbd_state], ST_SHIFT
        jmp     .ret
.up:    and     byte [kbd_state], not ST_SHIFT
        jmp     .ret
.key:   cmp     ebx, KEYS
        jae     .ret
        mov     al, [keymap + ebx]
        test    byte [kbd_state], ST_SHIFT
        jz      .caps
        mov     al, [keymap_shift + ebx]
.caps:  test    byte [kbd_state], ST_CAPS
        jz      .got
        mov     ah, al                  ; CapsLock меняет регистр только у букв
        or      ah, 20h
        cmp     ah, 'a'
        jb      .got
        cmp     ah, 'z'
        ja      .got
        xor     al, 20h
.got:   test    al, al
        jz      .ret
        call    line_input
.ret:   pop     ebx
        pop     eax
        ret

; line_input: al = символ; редактирование строки ввода
line_input:
        cmp     dword [line_ready], 0   ; прошлая строка ещё не обработана
        jne     .ret
        mov     ebx, [line_len]
        cmp     al, 10
        jne     .bs
        mov     byte [line + ebx], 0    ; Enter: строка готова
        mov     dword [line_ready], 1
        call    putc
        ret
.bs:    cmp     al, 8
        jne     .chr
        test    ebx, ebx
        jz      .ret
        dec     dword [line_len]
        call    putc
        ret
.chr:   cmp     ebx, LINE_MAX - 1
        jae     .ret
        mov     [line + ebx], al
        inc     dword [line_len]
        call    putc
.ret:   ret

ticks       dd 0
kbd_state   db 0
keymap      db 0, 27, '1234567890-=', 8, 9, 'qwertyuiop[]', 10
            db 0, 'asdfghjkl;', 39, '`', 0, '\zxcvbnm,./', 0, '*', 0, ' '
KEYS = $ - keymap
keymap_shift db 0, 27, '!@#$%^&*()_+', 8, 9, 'QWERTYUIOP{}', 10
            db 0, 'ASDFGHJKL:"~', 0, '|ZXCVBNM<>?', 0, '*', 0, ' '
