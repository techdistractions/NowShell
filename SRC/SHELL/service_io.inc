/* Shared non-overwriting destination creation, used by Copy and editor. */
create_new:
 /* DOS 3+ atomic create-new; DOS 2 fallback checks for missing file. */
 mov dx,offset input
 xor cx,cx
 mov ah,0x5b
 push dx
 int 0x21
 pop dx
 jnc new_ok
 dec ax
 jne new_fail
 push dx
 call open_existing
 pop dx
 jc copy_missing_again
 xchg ax,bx
 call close_handle
new_fail:
 stc
new_ok:
 ret
copy_missing_again:
 dec ax
 dec ax
 jne new_fail
 xor cx,cx
 mov ah,0x3c
 int 0x21
 ret
/* Shared DOS file I/O services. Near calls, no runtime modules.
   BX = DOS handle; DS:DX source/destination uses shell buffer.
   CF and AX retain DOS result. read_close propagates either read or close error. */
open_source:
 mov dx,offset source
open_existing:
 mov ax,0x3d00
 int 0x21
 ret
read_buffer:
 mov cx,8192
 mov ah,0x3f
 jmp io_buffer
write_buffer:
 mov bx,di
 mov ah,0x40
io_buffer:
 mov dx,offset buffer
 int 0x21
 ret
close_handle:
 mov ah,0x3e
 int 0x21
 ret
read_close:
 /* DOS AH=3Fh preserves BX (handle); AX and CF are results. */
 call read_buffer
 push ax
 pushf
 call close_handle
 pop ax /* saved read FLAGS; POP leaves close CF intact */
 jc read_close_flags
 shr ax,1 /* recover read CF */
read_close_flags:
 pop ax /* restore read result without changing CF */
 ret
