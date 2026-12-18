; bss.inc — неинициализированные данные: в файл образа не попадают,
; загрузчик обнуляет область от load_end до bss_end.
line_len   rd 1
line_ready rd 1
line       rb LINE_MAX
