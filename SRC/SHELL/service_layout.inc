/* One geometry service for startup, WM_SIZE, and Columns. Query actual
   client dimensions rather than relying on resize payload. Move children
   with redraw enabled and invalidate the parent after all moves. */
/* Reuse one imported GetClientRect for the native startup control metric
   and all subsequent parent layouts. */
layout_get_rect:
 push ax
 ptr layout_rect
 api 2,33 /* GetClientRect */
 ret
layout_window:
 /* Zero means idle. Underflow sets CF only for the outermost call. */
 sub byte ptr [layout_busy],1
 jnc layout_done
 mov ax,[main]
 call layout_get_rect
 cmp word ptr [layout_rect+4],128
 jb layout_done
 mov ax,96
 cmp byte ptr [layout_compact],0
 je layout_height
 mov al,72
layout_height:
 cmp [layout_rect+6],ax
 jb layout_done
 mov si,offset layout_table
layout_next:
 cld
 .byte 0x2e
 lodsb
 or al,al
 jz layout_repaint
 cbw
 call get_item
 push ax
 mov bx,[layout_rect+4]
 mov dx,[layout_rect+6]
 mov cx,4
layout_arg:
 .byte 0x2e
 lodsb
 /* CX parity selects y/height. Scale their signed offsets to 3/4
    on low-font displays; preserve actual client height and widths. */
 test byte ptr [layout_compact],cl
 jz layout_unscaled
 mov ah,al
 sar ah,1
 sar ah,1
 sub al,ah
layout_unscaled:
 cbw
 or ax,ax
 jns layout_absolute
 add ax,bx
layout_absolute:
 push ax
 xchg bx,dx
 loop layout_arg
 zero /* defer child repaint until parent invalidation */
 api 2,56 /* MoveWindow */
 jmp layout_next
layout_repaint:
 push word ptr [main]
 zero
 push ax
 inc ax
 push ax
 api 2,125 /* InvalidateRect(NULL,TRUE), parent client */
layout_done:
 inc byte ptr [layout_busy]
 ret
layout_table:
 .byte 8,2,2,-4,18
 .byte 7,2,22,-4,-68
 .byte 6,2,-42,-4,18
 .byte 9,2,22,-4,-24
 .byte 3,2,-20,70,18
 .byte 4,74,-21,-126,20
 .byte 1,-48,-21,46,20
 .byte 0
