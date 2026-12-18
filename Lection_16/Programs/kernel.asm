; kernel.asm — ядро MiniKernel целиком на FASM, без компоновщика.
; Сборка одной командой:   fasm kernel.asm kernel.bin
; Запуск:                   qemu-system-i386 -kernel kernel.bin
; FASM сразу строит готовый образ, который загрузчики Multiboot (GRUB, QEMU)
; размещают с адреса 100000h: все адреса известны ещё при ассемблировании.
format binary
use32
org 100000h

include 'macros.inc'

; ---------- Заголовок Multiboot ----------
; Образ — не ELF, поэтому загрузчику нужно явно сообщить, куда и что загружать:
; это делает бит 16 флагов («a.out kludge») и пять дополнительных полей заголовка.
MB_MAGIC    = 1BADB002h
MB_ALIGN    = 1 shl 0                   ; модули выравнивать на страницу
MB_MEMINFO  = 1 shl 1                   ; передать сведения о памяти
MB_ADDRESS  = 1 shl 16                  ; адреса загрузки — в полях заголовка
MB_FLAGS    = MB_ALIGN or MB_MEMINFO or MB_ADDRESS

align 4
mb_header:
        dd      MB_MAGIC
        dd      MB_FLAGS
        dd      -(MB_MAGIC + MB_FLAGS)  ; контрольная сумма: сумма трёх полей = 0
        dd      mb_header               ; header_addr — где окажется сам заголовок
        dd      mb_header               ; load_addr   — начало загружаемого образа
        dd      load_end                ; load_end_addr — конец данных в файле
        dd      bss_end                 ; bss_end_addr  — конец обнуляемой области
        dd      start                   ; entry_addr  — точка входа

; ---------- Точка входа ----------
; Загрузчик передаёт управление в защищённом режиме, прерывания запрещены:
; EAX = 2BADB002h, EBX = адрес структуры multiboot_info.
start:
        mov     esp, stack_top
        mov     [mb_magic], eax
        mov     [mb_info], ebx
        call    gdt_init                ; собственные сегменты вместо сегментов загрузчика
        call    kmain
.hang:  cli
        hlt
        jmp     .hang

include 'vga.inc'
include 'gdt.inc'
include 'idt.inc'
include 'devices.inc'
include 'syscall.inc'
include 'shell.inc'

; ---------- Главная функция ----------
kmain:
        call    clear
        cmp     dword [mb_magic], 2BADB002h
        je      .ok
        mov     esi, s_nomb
        call    puts
        ret
.ok:    mov     byte [color], 0Ah
        mov     esi, s_start
        call    puts
        mov     byte [color], 07h
        call    pic_remap
        call    pit_init
        lidt    [idtr]                  ; таблица IDT построена ассемблером целиком
        sti
        mov     eax, SYS_WRITE          ; проверка собственного системного вызова
        mov     ebx, s_sysmsg
        mov     ecx, S_SYSMSG_LEN
        int     SYSCALL_VECTOR
        jmp     shell                   ; командный интерпретатор не возвращается

; ---------- Данные ----------
s_nomb     db 'Error: not loaded by a Multiboot loader', 10, 0
s_start    db 'MiniKernel (pure FASM) started', 10, 0
s_sysmsg   db 'System call int 0x80 works', 10
S_SYSMSG_LEN = $ - s_sysmsg

load_end:                               ; всё, что ниже, в файл не попадает

; ---------- Неинициализированные данные (обнуляет загрузчик) ----------
align 4
mb_magic   rd 1
mb_info    rd 1
include 'bss.inc'
align 16
           rb 16384                     ; стек ядра — 16 Кбайт
stack_top:
bss_end:

; Проверки на этапе ассемблирования
assert mb_header - $$ < 8192            ; заголовок — в первых 8 Кбайт образа
assert mb_header mod 4 = 0
