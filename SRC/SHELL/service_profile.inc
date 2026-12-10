/* AX=section, DX=key, BX=default, DS:SI=128-byte output. */
profile_read:
 push ds
 push ax
 push ds
 push dx
 push ds
 push bx
 push ds
 push si
 p 128
 api 1,58 /* GetProfileString */
 ret
