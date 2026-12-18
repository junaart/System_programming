; syscall.inc — системные вызовы собственного ядра через int 80h.
; Номер вызова — в EAX, аргументы — в EBX, ECX; результат возвращается в EAX
; записью в сохранённый кадр: его восстановит popad в isr_common.

SYS_WRITE = 1                           ; write(EBX = буфер, ECX = длина)
SYS_TICKS = 2                           ; ticks(): число тиков таймера

; syscall_handler: ebp = адрес кадра
syscall_handler:
        mov     eax, [ebp + F_EAX]
        cmp     eax, SYS_WRITE
        je      .write
        cmp     eax, SYS_TICKS
        je      .ticks
        mov     dword [ebp + F_EAX], -1 ; неизвестный вызов
        ret
.write: mov     esi, [ebp + F_EBX]
        mov     ecx, [ebp + F_ECX]
        mov     [ebp + F_EAX], ecx      ; результат — число выведенных байтов
        jecxz   .done
.next:  lodsb
        call    putc
        loop    .next
.done:  ret
.ticks: mov     eax, [ticks]
        mov     [ebp + F_EAX], eax
        ret
