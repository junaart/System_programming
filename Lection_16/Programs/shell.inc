; shell.inc — командный интерпретатор.
; Команды перечислены в таблице: запись строит макрос command (macros.inc).
; Чтобы добавить команду, достаточно одной строки в таблице и обработчика.

commands:
        command 'help',   cmd_help
        command 'clear',  clear
        command 'ticks',  cmd_ticks
        command 'uptime', cmd_uptime
        command 'mem',    cmd_mem
        command 'div0',   cmd_div0
        command 'reboot', cmd_reboot
        dd      0                       ; конец таблицы

; shell: приглашение, ожидание строки, выполнение команды — бесконечно
shell:
        mov     esi, s_prompt
        call    puts
.wait:  cmp     dword [line_ready], 0
        jne     .run
        hlt                             ; спим до следующего прерывания
        jmp     .wait
.run:   mov     esi, line
        call    execute
        mov     dword [line_len], 0
        mov     dword [line_ready], 0
        jmp     shell

; execute: esi = строка; найти команду в таблице и вызвать обработчик
execute:
        cmp     byte [esi], 0
        je      .ret                    ; пустая строка
        mov     ebx, commands
.next:  mov     edx, [ebx]              ; адрес обработчика
        test    edx, edx
        jz      .unknown
        lea     edi, [ebx + 4]          ; имя команды
        call    streq
        je      .found
.skip:  inc     edi                     ; перейти за нуль-терминатор имени
        cmp     byte [edi - 1], 0
        jne     .skip
        mov     ebx, edi
        jmp     .next
.found: jmp     edx                     ; обработчик вернётся сразу в shell
.unknown:
        push    esi
        mov     esi, s_unknown
        call    puts
        pop     esi
        call    puts
        mov     al, 10
        call    putc
.ret:   ret

; streq: esi, edi — строки; ZF = 1, если равны; edi остаётся в начале строки
streq:
        push    eax
        push    esi
        push    edi
.cmp:   mov     al, [esi]
        cmp     al, [edi]
        jne     .ret
        test    al, al
        jz      .ret
        inc     esi
        inc     edi
        jmp     .cmp
.ret:   pop     edi                     ; pop флаги не меняет
        pop     esi
        pop     eax
        ret

; ---------- Обработчики команд ----------
cmd_help:                               ; имена команд берутся из той же таблицы
        mov     esi, s_cmds
        call    puts
        mov     ebx, commands
.next:  cmp     dword [ebx], 0
        je      .done
        lea     esi, [ebx + 4]
        call    puts
        mov     al, ' '
        call    putc
.skip:  inc     esi
        cmp     byte [esi - 1], 0
        jne     .skip
        mov     ebx, esi
        jmp     .next
.done:  mov     al, 10
        jmp     putc

cmd_ticks:                              ; через собственный системный вызов
        mov     eax, SYS_TICKS
        int     SYSCALL_VECTOR
        mov     ecx, 10
        call    put_uint
        mov     al, 10
        jmp     putc

cmd_uptime:
        mov     eax, [ticks]
        xor     edx, edx
        mov     ecx, TIMER_HZ
        div     ecx
        mov     ecx, 10
        call    put_uint
        mov     esi, s_sec
        jmp     puts

cmd_mem:                                ; сведения о памяти от загрузчика Multiboot
        mov     ebx, [mb_info]
        test    dword [ebx], 1          ; бит 0 flags: поля mem_lower/mem_upper есть
        jz      .none
        mov     esi, s_mem1
        call    puts
        mov     eax, [ebx + 4]          ; mem_lower, Кбайт
        mov     ecx, 10
        call    put_uint
        mov     esi, s_mem2
        call    puts
        mov     eax, [ebx + 8]          ; mem_upper, Кбайт
        call    put_uint
        mov     esi, s_mem3
        jmp     puts
.none:  mov     esi, s_nomem
        jmp     puts

cmd_div0:                               ; деление на ноль -> исключение #DE
        mov     eax, 1
        xor     edx, edx
        xor     ecx, ecx
        div     ecx
        ret

cmd_reboot:                             ; импульс сброса через контроллер 8042
        outb    64h, 0FEh
        ret

s_prompt   db '> ', 0
s_unknown  db 'Unknown command: ', 0
s_cmds     db 'Commands: ', 0
s_sec      db ' s', 10, 0
s_mem1     db 'Memory: lower = ', 0
s_mem2     db ' KB, upper = ', 0
s_mem3     db ' KB', 10, 0
s_nomem    db 'No memory information', 10, 0
