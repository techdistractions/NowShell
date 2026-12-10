/* Native top-level tiled window (no modeless dialog). All six child
   controls share CreateWindow. The two EDITs use NULL initial titles,
   application instance and a separate SetWindowText. */
native_start:
 /* Direct callback, DS=SS, CS_HREDRAW|VREDRAW,
    numeric background brush, class name in data, menu created before window. */
 mov bx,offset native_wc
 mov byte ptr [bx],3
 mov byte ptr [bx+16],6
 mov byte ptr [bx+22],offset native_class_data
 mov byte ptr [bx+2],offset dlgproc
 mov [bx+4],cs
 mov ax,[inst]
 mov [bx+10],ax
 mov [bx+24],ds
 .if SMALL_ICON
 push ax
 zero
 inc ax
 push ax
 api 2,174 /* LoadIcon: application instance, ordinal resource 1 */
 mov [native_wc+12],ax
 .endif
 ptr native_wc
 api 2,57
 or ax,ax
 jnz native_registered
 ret
native_registered:
 push word ptr [inst]
 zero
 inc ax
 push ax
 api 2,150 /* LoadMenu */
 or ax,ax
 jz native_start_ret
 xchg ax,bx

 call lean_menus_init
 call native_create_parent
 mov [main],ax
 or ax,ax
 jz native_start_ret

 /* Show the native parent before measuring its tiled client. */
 mov dx,1
 call show_window
 push word ptr [main]
 ptr native_rect
 api 2,33 /* GetClientRect */
 mov bx,offset native_rect+4
 mov ax,[bx]
 mov dx,[bx+2]
 call native_check_rect
 jae native_height_ok
 mov word ptr [bx],400
 mov word ptr [bx+2],132
native_height_ok:
 mov si,offset native_children
 mov di,6

native_child_loop:
 call native_create
 or ax,ax
 jz native_start_ret
 /* Child IDs are the final byte of each ten-byte record. */
 xor bx,bx
 mov bl,byte ptr cs:[si-1]
 shl bx,1
 mov [bx+native_handles],ax
 cmp di,3
 ja native_child_next
 mov dx,offset run_text
 je native_edit_text
 inc dx /* NUL immediately after > */
native_edit_text:
 call native_set_text
native_child_next:
 dec di
 jnz native_child_loop

 call font_init
 mov ax,[main]
native_start_ret:
 ret
native_create_parent:
 ptr native_class_data
 ptr caption
 p 0x00cf
 zero
 mov al,8
 push ax
 zero
 p 540
 p 180
 zero
 push bx
 push word ptr [inst]
 push ax
 push ax
 jmp native_create_call
native_create:
 push ds
 xor ax,ax
 .byte 0x2e
 lodsb
 push ax
 xor ax,ax
 push ax
 push ax
 .byte 0x2e
 lodsw
 push ax
 .byte 0x2e
 lodsw
 push ax
 /* Compact signed geometry: negative values are relative to client edge.
    These pushes are in the CreateWindow caller itself, not a near helper. */
native_geometry:
 mov bx,[native_rect+4]
 mov dx,[native_rect+6]
 mov cx,4
native_geom_arg:
 .byte 0x2e
 lodsb
 cbw
 or ax,ax
 jns native_geom_push
 add ax,bx
native_geom_push:
 push ax
 xchg bx,dx
 loop native_geom_arg
 cmp byte ptr [valid_list],2
 je native_move_args
 push word ptr [main]
 xor ax,ax
 .byte 0x2e
 lodsb
 push ax
 push word ptr [inst]
 zero
 push ax
native_create_call:
 api 2,41 /* CreateWindow */
 ret
native_move_args:
 inc si
 p 1
 api 2,56 /* MoveWindow, only after completed population */
 ret
native_resize:
 cmp byte ptr [valid_list],1
 jne native_resize_done
 cmp byte ptr [bp+10],1 /* minimized */
 je native_resize_done
 mov ax,[bp+6] /* lParam low word = client width */
 mov dx,[bp+8] /* lParam high word = client height */
 call native_check_rect
 jb native_resize_done
 mov [native_rect+4],ax
 mov [native_rect+6],dx
 inc byte ptr [valid_list]
 mov si,offset native_children
 mov di,6
native_move_loop:
 call native_move_one
 dec di
 jnz native_move_loop
 dec byte ptr [valid_list]
native_resize_done:
 jmp false /* native default processing */
native_check_rect:
 cmp ax,160
 jb native_rect_ret
 cmp dx,72
native_rect_ret:
 ret
native_move_one:
 mov al,byte ptr cs:[si+9]
 cbw
 add si,5
 call get_item
 push ax
 jmp native_geometry
native_children:
 .byte native_static
 .word 0x5000,0
 .byte 2,2,-4,14,8
 .byte native_list
 .word 0x40a1,3
 .byte 2,18,-4,-50,7
 .byte native_static
 .word 0x5000,0
 .byte 2,-31,-4,14,6
 .byte native_static
 .word 0x5000,0
 .byte 2,-15,70,14,3
 .byte native_edit
 .word 0x5081,0x0080
 .byte 74,-16,-78,15,4
 .byte native_edit
 .word 0x40a1,0x1044
 .byte 2,18,-4,-20,9

/* GetProfileString(section, NULL, "", buffer, capacity) enumerates keys.
   Keep original key strings immutable for lookup, and use offsets as IDs.
   Win1 removes ampersands from scratch labels; Win2+ keeps them. */
lean_menus_init:
 push bp
 push bx
 api 1,3 /* GetVersion: AL major */
 mov [font_version],al
 cmp al,2
 sbb bp,bp /* -1 Win1; 0 Win2+ */
 pop bx
 mov si,offset lean_keys
 mov ax,3
 call lean_enum
 mov si,offset lean_filter_keys
 mov ax,1
 call lean_enum
 .if LEAN_UX == 63
 mov [view_menu],di
 .endif
 pop bp
 ret
lean_enum:
 push bx /* save root for caller */
 push bx
 push ax
 api 2,159 /* GetSubMenu */
 xchg ax,di
 or di,di
 jz lean_menus_done
 xor bx,bx
 mov dx,bx
 mov cx,1024
 call lean_profile
 cmp ax,1022
 jae lean_menus_done
lean_next_key:
 cmp byte ptr [si],0
 je lean_menus_done
 push di
 zero
 push ds
 mov bx,offset buffer
 push bx
 push si
 p 0x100
lean_label:
 lodsb
 cmp al,'&'
 jne lean_label_char
 or bp,bp
 jnz lean_label
lean_label_char:
 mov [bx],al
 inc bx
 or al,al
 jnz lean_label
 api 2,153 /* ChangeMenu */
 or ax,ax
 jnz lean_next_key
lean_menus_done:
 pop bx
 ret
/* BX:DX = key (0:0 to enumerate), DS:SI result, CX capacity.
   Select section by key offset, or cache address during enumeration. */
lean_profile:
 mov ax,dx
 or ax,si
 test ah,4 /* 2KiB-aligned caches; input < 1024 */
 mov ax,offset lean_section
 jz lean_profile_args
 mov ax,offset lean_patterns
lean_profile_args:
 push ds
 push ax
 push bx
 push dx
 ptr empty
 push ds
 push si
 push cx
 api 1,58
 ret

.include "service_font.inc"
