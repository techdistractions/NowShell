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
 cmp ax,1
 jne new_fail
 push dx
 .if COMPACT_EDIT
 call open_existing
 .else
 mov ax,0x3d00
 int 0x21
 .endif
 pop dx
 jc copy_missing_again
 xchg ax,bx
 call close_handle
new_fail:
 stc
new_ok:
 ret
copy_missing_again:
 cmp ax,2
 jne new_fail
 xor cx,cx
 mov ah,0x3c
 int 0x21
 ret
/* Shared DOS file I/O services. Near calls, no runtime modules.
   BX = DOS handle; DS:DX source/destination uses shell buffer.
   CF and AX retain DOS result. read_close propagates either read or close error. */
 .if COMPACT_EDIT
open_source:
 mov dx,offset source
open_existing:
 mov ax,0x3d00
 int 0x21
 ret
 .endif
 .if TEXT_MODE || COMPACT_EDIT || VIEW_ONLY
read_buffer:
 mov cx,8192
 mov ah,0x3f
 .if TINY_EDIT
 jmp io_buffer
 .else
 mov dx,offset buffer
 int 0x21
 ret
 .endif
 .endif
 .if TEXT_MODE == 2 || COMPACT_EDIT
write_buffer:
 mov bx,[dst_handle]
 mov ah,0x40
 .if TINY_EDIT
io_buffer:
 .endif
 mov dx,offset buffer
 int 0x21
 ret
 .endif
close_handle:
 mov ah,0x3e
 int 0x21
 ret
 .if COMPACT_EDIT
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
 .endif
