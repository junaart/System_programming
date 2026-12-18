; gdt.inc — глобальная таблица дескрипторов.
; Таблица целиком строится при ассемблировании макросом descriptor:
; во время работы ядру остаётся только загрузить её командой lgdt.

CODE_SEL = 08h                          ; селекторы: индекс дескриптора * 8
DATA_SEL = 10h

align 8
gdt:
        dq      0                                   ; 0: нулевой дескриптор
        descriptor 0, 0FFFFFh, 9Ah, 0Ch             ; 1: код, кольцо 0, 4 Гбайт
        descriptor 0, 0FFFFFh, 92h, 0Ch             ; 2: данные, кольцо 0, 4 Гбайт
gdt_end:

gdtr:   dw      gdt_end - gdt - 1                   ; предел таблицы
        dd      gdt                                 ; линейный адрес

; gdt_init: загрузить GDT и перезагрузить все сегментные регистры
gdt_init:
        lgdt    [gdtr]
        mov     ax, DATA_SEL
        mov     ds, ax
        mov     es, ax
        mov     fs, ax
        mov     gs, ax
        mov     ss, ax
        jmp     CODE_SEL:.reload        ; дальний переход загружает CS
.reload:
        ret
