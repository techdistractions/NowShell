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
 .if WIN1_FIX
 /* Zero means idle. Underflow sets CF only for the outermost call. */
 sub byte ptr [layout_busy],1
 jnc layout_done
 .endif
 mov ax,[main]
 call layout_get_rect
 .if FREEMEM
 cmp word ptr [layout_rect+4],180
 .else
 cmp word ptr [layout_rect+4],128
 .endif
 jb layout_done
 .if WIN1_FIX == 5
 cmp word ptr [layout_rect+6],72
 .elseif STATS && ROUNDTRIP_EDIT
 mov ax,96
 cmp byte ptr [layout_compact],0
 je layout_height
 mov al,72
layout_height:
 cmp [layout_rect+6],ax
 .else
 cmp word ptr [layout_rect+6],76
 .endif
 jb layout_done
 mov si,offset layout_table
layout_next:
 cld
 .byte 0x2e
 lodsb
 or al,al
 jz layout_repaint
 .if DUAL_PANE
 pushf /* preserve sign of private half-width ID across GetDlgItem */
 and al,0x7f /* high bit denotes half-width geometry */
 .endif
 cbw
 .if SWITCH_COLUMNS
 cmp al,30
 jne layout_get
 cmp byte ptr [columns_on],0
 jne layout_get
 add si,4 /* hidden right list needs no move */
 jmp layout_next
layout_get:
 .endif
 call get_item
 .if DUAL_PANE
 popf
 .endif
 push ax
 mov bx,[layout_rect+4]
 mov dx,[layout_rect+6]
 .if DUAL_PANE
 jns layout_dual_full
 shr bx,1
layout_dual_full:
 .endif
 .if SWITCH_COLUMNS
 cmp byte ptr [columns_on],0
 je layout_full
 cmp byte ptr cs:[si-1],7
 je layout_half
 cmp byte ptr cs:[si-1],30
 jne layout_full
layout_half:
 shr bx,1
layout_full:
 .endif
 .if FREEMEM
 /* Widen existing button by 48 px. The textbox's signed-byte width
    offset would overflow, so bias only its horizontal extent. */
 cmp byte ptr cs:[si-1],4
 jne layout_command_width
 sub bx,48
layout_command_width:
 .endif
 mov cx,4
layout_arg:
 .byte 0x2e
 lodsb
 .if STATS && ROUNDTRIP_EDIT && WIN1_FIX != 5
 /* CX parity selects y/height. Scale their signed offsets to 3/4
    on low-font displays; preserve actual client height and widths. */
 test byte ptr [layout_compact],cl
 jz layout_unscaled
 mov ah,al
 sar ah,1
 sar ah,1
 sub al,ah
layout_unscaled:
 .endif
 cbw
 or ax,ax
 jns layout_absolute
 add ax,bx
layout_absolute:
 push ax
 xchg bx,dx
 loop layout_arg
 .if WIN1_FIX
 zero /* defer child repaint until parent invalidation */
 .else
 p 1
 .endif
 api 2,56 /* MoveWindow */
 jmp layout_next
layout_repaint:
 push word ptr [main]
 zero
 push ax
 .if LEAN_UX & 32
 inc ax
 push ax
 .else
 p 1
 .endif
 api 2,125 /* InvalidateRect(NULL,TRUE), parent client */
layout_done:
 .if WIN1_FIX
 inc byte ptr [layout_busy]
 .endif
 ret
layout_table:
 .if DUAL_PANE
 .byte 0x88,2,2,-4,18
 .if STATS && ROUNDTRIP_EDIT
 .byte 0x87,2,22,-4,-68
 .byte 0x86,2,-42,-4,18
 .else
 .byte 0x87,2,24,-4,-54
 .endif
 .byte 0x9f,-1,2,-2,18
 .if STATS && ROUNDTRIP_EDIT
 .byte 0x9e,-1,22,-2,-68
 .byte 0x9d,-1,-42,-2,18
 .else
 .byte 0x9e,-1,24,-2,-54
 .endif
 .else
 .if WIN1_FIX == 5
 .byte 8,2,2,-4,14
 .byte 7,2,17,-4,-51
 .byte 6,2,-31,-4,14
 .else
 .byte 8,2,2,-4,18
 .if STATS && ROUNDTRIP_EDIT
 .byte 7,2,22,-4,-68
 .byte 6,2,-42,-4,18
 .else
 .byte 7,2,24,-4,-54
 .endif
 .endif
 .endif
 .if SWITCH_COLUMNS
 .if STATS && ROUNDTRIP_EDIT
 .byte 30,-1,22,-2,-68
 .else
 .byte 30,-1,24,-2,-54
 .endif
 .endif
 .if COMPACT_EDIT && !LINE_EDIT
 .if MARKED_DEST
 .if WIN1_FIX != 4
 .if WIN1_FIX == 5
 .byte 9,2,17,-4,-18
 .else
 .byte 9,2,22,-4,-24
 .endif
 .endif
 .else
 .if WIN1_FIX != 4
 .byte 9,2,22,-4,-50
 .endif
 .endif
 .endif
 .if WIN1_FIX == 5
 .byte 3,2,-15,70,14
 .else
 .byte 3,2,-20,70,18
 .endif
 .if WIN1_FIX != 4
 .if WIN1_FIX == 5
 .byte 4,74,-15,-126,15
 .else
 .byte 4,74,-21,-126,20
 .endif
 .endif
 .if FREEMEM
 .byte 1,-96,-21,94,20
 .else
 .if WIN1_FIX == 5
 .byte 1,-48,-15,46,15
 .else
 .byte 1,-48,-21,46,20
 .endif
 .endif
 .byte 0
