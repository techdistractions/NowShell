/* Cached profile-driven menus: 4 numbered entries per section, 128 bytes
   per record. One parser and ChangeMenu call site. USER copies menu text;
   cache remains immutable for launch and filter use. */
menus_init:
 push word ptr [main]
 api 2,157 /* GetMenu */
 or ax,ax
 jz menus_done
 mov [menu_root],ax
 xor di,di /* slot index */
 mov si,offset menu_cache
menu_group:
 push word ptr [menu_root]
 mov ax,3
 or di,di
 jz menu_group_index
 inc ax
menu_group_index:
 push ax
 api 2,159 /* GetSubMenu */
 mov [menu_popup],ax
 mov byte ptr [menu_key],'1'
menu_read:
 cmp word ptr [menu_popup],0
 je menu_advance
 mov ax,offset filter_section
 cmp di,8
 jb menu_section
 mov ax,offset program_section
menu_section:
 mov dx,offset menu_key
 mov bx,offset empty
 call profile_read
 dec ax
 cmp ax,126 /* accepts original lengths 1..126 only */
 jae menu_advance
 mov bx,si
 cmp byte ptr [bx],'|'
 je menu_advance
menu_split:
 mov al,[bx]
 inc bx
 or al,al
 jz menu_advance
 cmp al,'|'
 jne menu_split
 cmp byte ptr [bx],0
 je menu_advance
 mov byte ptr [bx-1],0
 push bx
 push word ptr [menu_popup]
 zero
 push ds
 push si
 mov ax,di
 shr ax,1
 add ax,40
 push ax
 p 0x100 /* MF_APPEND | MF_STRING */
 api 2,153 /* ChangeMenu */
 pop dx
 or ax,ax
 jz menu_advance
 mov [menu_values+di],dx
menu_advance:
 add si,128
 inc di
 inc di
 inc byte ptr [menu_key]
 test di,6
 jnz menu_read
 cmp di,16
 jb menu_group
menus_done:
 ret
/* IDs 40..43 filter, 44..47 launch. Missing/failed entries are inert. */
configured_action:
 mov bx,ax
 shl bx,1
 mov si,[menu_values+bx-80]
 or si,si
 jz menu_return
 cmp ax,44
 jb filter_select
 .if COMPACT_EDIT
 call copy_input_z
 .else
 mov di,offset input
 call copy_z
 .endif
 /* reset_mode clears the control, not the cached command buffer. */
 call reset_mode
 jmp launch_input
filter_select:
 mov dx,si
 mov bx,0x010c
 call validate_chars
 jnc filter_ok_menu
menu_error:
 jmp failed
filter_ok_menu:
 mov [active_filter],dx
 jmp refresh
filter_all:
 xor ax,ax
 mov [active_filter],ax
 jmp refresh
menu_return:
 ret /* callback success continuation */

