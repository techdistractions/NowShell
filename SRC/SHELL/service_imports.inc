/* Resident-library import resolution. USER and KERNEL are resolved once
   after InitApp, with optional GDI resolution only for a requested font.
   Each group contains a data-segment module-name offset and ordinal bytes.
   A zero ordinal ends the group; a zero module offset ends the table. */
resolve_user:
 mov si,offset user_ordinals
 mov di,offset api_slot_2_106
 jmp resolve_module
resolve_gdi:
 mov si,offset gdi_ordinals
 mov di,offset api_slot_3_57
resolve_module:
 push bp
resolve_group:
 .byte 0x2e
 lodsw
 or ax,ax
 jz resolve_ok
 push ds
 push ax
 api 1,47 /* GetModuleHandle */
 or ax,ax
 jz resolve_bad
 xchg ax,bp
resolve_next:
 xor ax,ax
 .byte 0x2e
 lodsb
 or al,al
 jz resolve_group
 push bp
 cwd
 push dx
 push ax
 api 1,50 /* GetProcAddress */
 or dx,dx
 jnz resolve_store
 cmp di,offset api_slot_2_106
 jne resolve_bad
 xor ax,ax
resolve_store:
 push ds
 pop es
 stosw
 xchg ax,dx
 stosw
 jmp resolve_next
resolve_bad:
 stc
resolve_ok:
 pop bp
 ret
user_ordinals:
 .word module_user
 .byte 106,1,2,6,22,33,37,41,42,56,57,69,99,100,101,107,108,113,114,150,153,154,159,173,174,0
 .word module_kernel
 .byte 3,25,58,0
 .word 0
gdi_ordinals:
 .word module_gdi
 .byte 57,69,0
 .word 0

