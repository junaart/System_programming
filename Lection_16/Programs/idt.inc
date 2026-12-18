; idt.inc — прерывания: заглушки обработчиков, таблица IDT и общий обработчик.

SYSCALL_VECTOR = 80h

; Кадр стека в общем обработчике (после pushad). Блок virtual описывает
; раскладку, ничего не помещая в образ: метки внутри — просто смещения.
virtual at 0
F_EDI    dd ?
F_ESI    dd ?
F_EBP    dd ?
F_ESP    dd ?
F_EBX    dd ?
F_EDX    dd ?
F_ECX    dd ?
F_EAX    dd ?
F_VECTOR dd ?                           ; номер вектора — кладёт заглушка
F_ERR    dd ?                           ; код ошибки — процессор или заглушка
F_EIP    dd ?                           ; дальше — то, что положил процессор
F_CS     dd ?
F_EFLAGS dd ?
end virtual

; Заглушки для векторов 0–47. Директива rept повторяет блок 48 раз, n = 0..47;
; isr_#n склеивает имя метки: isr_0, isr_1, ... Для векторов 8, 10–14, 17, 21,
; 29 и 30 процессор сам кладёт код ошибки, для остальных кладём 0.
rept 48 n:0
{
isr_#n:
   if ~ (n = 8 | n = 10 | n = 11 | n = 12 | n = 13 | n = 14 | n = 17 | n = 21 | n = 29 | n = 30)
        push    dword 0
   end if
        push    dword n
        jmp     isr_common
}

isr_syscall:
        push    dword 0
        push    dword SYSCALL_VECTOR
        jmp     isr_common

; Таблица IDT тоже строится ассемблером: адреса заглушек — константы.
align 8
idt:
rept 48 n:0
{
        gate    isr_#n, 8Eh             ; P=1, DPL=0, 32-битный шлюз прерывания
}
        times   (SYSCALL_VECTOR - 48) dq 0
        gate    isr_syscall, 0EEh       ; DPL=3: int 80h доступен и из кольца 3
        times   (255 - SYSCALL_VECTOR) dq 0
idt_end:

idtr:   dw      idt_end - idt - 1
        dd      idt

; Общая часть всех обработчиков
isr_common:
        pushad
        cld
        mov     ebp, esp                ; ebp — адрес кадра
        mov     eax, [ebp + F_VECTOR]
        cmp     eax, 32
        jb      exception
        cmp     eax, SYSCALL_VECTOR
        jne     .irq
        call    syscall_handler
        jmp     .ret
.irq:   call    irq_handler             ; eax = номер вектора
.ret:   popad                           ; EAX мог измениться: результат вызова
        add     esp, 8                  ; убрать номер вектора и код ошибки
        iretd

; exception: сообщение об исключении и остановка системы
exception:
        mov     byte [color], 4Fh       ; белый на красном
        mov     esi, s_exc
        call    puts
        mov     ecx, 10
        call    put_uint                ; номер вектора
        mov     esi, s_colon
        call    puts
        mov     esi, [exc_name + eax*4]
        call    puts
        mov     esi, s_err
        call    puts
        mov     eax, [ebp + F_ERR]
        call    put_hex8
        mov     esi, s_eip
        call    puts
        mov     eax, [ebp + F_EIP]
        call    put_hex8
        mov     esi, s_halt
        call    puts
.hang:  cli
        hlt
        jmp     .hang

exc_name   dd e0, e1, e2, e3, e4, e5, e6, e7, e8, e9, e10, e11, e12, e13, e14, e15
           dd e16, e17, e18, e19, e20, e21
           times 10 dd e15
e0  db 'Divide error', 0
e1  db 'Debug', 0
e2  db 'NMI', 0
e3  db 'Breakpoint', 0
e4  db 'Overflow', 0
e5  db 'BOUND range', 0
e6  db 'Invalid opcode', 0
e7  db 'Device not available', 0
e8  db 'Double fault', 0
e9  db 'Coprocessor overrun', 0
e10 db 'Invalid TSS', 0
e11 db 'Segment not present', 0
e12 db 'Stack fault', 0
e13 db 'General protection', 0
e14 db 'Page fault', 0
e15 db 'Reserved', 0
e16 db 'x87 FPU error', 0
e17 db 'Alignment check', 0
e18 db 'Machine check', 0
e19 db 'SIMD FP exception', 0
e20 db 'Virtualization', 0
e21 db 'Control protection', 0
s_exc   db 10, 'EXCEPTION ', 0
s_colon db ': ', 0
s_err   db '  err=', 0
s_eip   db '  eip=', 0
s_halt  db 10, 'System halted.', 0
