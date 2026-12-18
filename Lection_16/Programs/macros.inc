; macros.inc — макросы MiniKernel: порты ввода-вывода и дескрипторы.

; Запись байта в порт с номером меньше 100h: outb 20h, 11h
macro outb port*, value*
{
        mov     al, value
        out     port, al
}

; Пауза при работе с медленными устройствами: запись в неиспользуемый порт 80h
macro io_wait
{
        out     80h, al
}

; Дескриптор сегмента (8 байт). Поля разбросаны по дескриптору
; по историческим причинам (совместимость с 80286) — макрос собирает их.
;   base — 32-битная база, limit — 20-битный предел,
;   access — байт доступа, flags — 4 бита (гранулярность, разрядность).
macro descriptor base*, limit*, access*, flags*
{
        dw      limit and 0FFFFh
        dw      base and 0FFFFh
        db      (base shr 16) and 0FFh
        db      access
        db      ((limit shr 16) and 0Fh) or (flags shl 4)
        db      base shr 24
}

; Шлюз прерывания в IDT (8 байт): адрес обработчика также разбит на две части.
; Адрес известен при ассемблировании, потому что образ собирается с org 100000h.
macro gate handler*, attr*
{
        dw      handler and 0FFFFh      ; младшие 16 бит адреса
        dw      CODE_SEL                ; селектор сегмента кода
        db      0
        db      attr                    ; P, DPL, тип шлюза
        dw      handler shr 16          ; старшие 16 бит адреса
}

; Запись таблицы команд интерпретатора: адрес обработчика и имя команды
macro command name*, handler*
{
        dd      handler
        db      name, 0
}
