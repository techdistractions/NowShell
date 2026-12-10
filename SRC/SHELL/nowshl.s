/* NowShell b62 - native command keyboard, no Go button, 8086. */
.intel_syntax noprefix
.code16
.arch i8086
.include "profile.inc"
.macro api mod, ord
 .if (\mod == 2 && \ord != 5) || \mod == 3 || (\mod == 1 && (\ord == 3 || \ord == 25 || \ord == 58))
 lcall [api_slot_\mod\()_\ord]
 .else
api_site_\@:
 .byte 0x9a
 .word 0xffff, 0x8000 + (\mod * 4096) + \ord
 .endif
 .if WIN1_FIX == 6 && !(\mod == 1 && \ord == 91) && !(\mod == 3 && \ord == 69) && !(\mod == 2 && (\ord == 2 || \ord == 6 || (\ord == 107 && !APPEARANCE)))
 push ss
 pop ds
 cld
 .endif
.endm
.macro p val
 mov ax, \val
 push ax
.endm
.macro ptr val
 push ds
 p "offset \val"
.endm
.macro zero
 xor ax,ax
 push ax
.endm
.macro mark idx
 .if TRACE && R6_PUMP
 .if R7_JOURNAL
 .if \idx == 7 || \idx == 9 || \idx >= 20
 .if \idx == 9 || \idx == 23
 push ax
 .endif
 mov al,65+\idx
 call trace
 .if \idx == 9 || \idx == 23
 pop ax
 .endif
 .endif
 .else
 .if \idx == 5 || \idx == 6 || \idx == 7 || \idx == 8 || \idx == 9 || \idx == 16 || \idx == 17 || \idx == 18 || \idx >= 19
 push ax
 mov al,65+\idx
 call trace
 pop ax
 .endif
 .endif
 .elseif TRACE && (WIN1_FIX != 7 || \idx == 8 || \idx == 9 || \idx == 16 || \idx == 18)
 push si
 mov si,offset trace_letters+\idx
 call trace
 pop si
 .endif
.endm
.text
.global start
start:
 api 1,91
 or ax,ax
 jz start_abort
 mov [inst],di
 .if TRACE && !R6_PUMP
 call trace_init
 .endif
 mark 0
 .if WIN1_FIX == 6
 zero
 api 1,30
 push word ptr [inst]
 .else
 push di
 zero
 api 1,30
 .endif
 mark 1
 api 2,5
 mark 2
 or ax,ax
 jz start_abort
 .if WIN1_FIX != 6
 push cs
 p "offset dlgproc"
 push word ptr [inst]
 api 1,51
 mark 3
 mov bx,ax
 or bx,dx
 jz start_abort
 .endif
 .if WIN1_FIX == 6
 call resolve_user
 jc start_abort
 call native_start
 .else
 .if SAFE_CALLBACK
 mov [cb],ax
 mov [cb+2],dx
 .else
 mov bx,ax
 .endif
 push word ptr [inst]
 zero
 .if LEAN_UX & 32
 inc ax
 push ax
 dec ax
 push ax
 .else
 p 1
 zero
 .endif
 .if SAFE_CALLBACK
 push word ptr [cb+2]
 push word ptr [cb]
 .else
 push dx
 push bx
 .endif
 mark 4
 api 2,89 /* CreateDialog */
 mark 5
 .endif /* native host / dialog */
native_started:
 or ax,ax
 jnz start_created
start_abort:
 jmp exit_dos
start_created:
 .if WIN1_FIX == 6
 call refresh
 .endif
 .if WIN1_FIX != 6
 mov [main],ax
 .endif
 .if WIN1_FIX == 7
 call own_edits_init
 mov ax,[main]
 .endif
 .if WIN1_FIX >= 5 && WIN1_FIX != 6
 cmp word ptr [edit_hwnd],0
 je start_abort
 cmp word ptr [preview_hwnd],0
 je start_abort
 .endif
 .if MENU_SERVICE
 call menus_init
 .endif
 .if EDIT_PATTERNS || APPEARANCE
 call preferences_init
 .endif
 .if TIMER_SERVICE && FREEMEM
 call sample_caption /* populate resource-free title before first visible frame */
 .endif
 .if MENU_SERVICE || EDIT_PATTERNS || APPEARANCE || (TIMER_SERVICE && FREEMEM)
 mov ax,[main]
 .endif
 /* R23: native_start shows the parent before measuring it. */
 .if !NO_RESIZE
 call layout_window
 .endif
 mark 6
 /* Let the normal native paint path run after the list is populated. */
 .if WIN1_FIX == 7
 call focus_list
 .endif
 mark 7
 .if TIMER_SERVICE
 call timer_start
 .endif
loop:
 .if TRACE && R6_PUMP
 mark 8
 .elseif TRACE
 cmp byte ptr [trace_loop],0
 jne get_msg
 mov byte ptr [trace_loop],1
 mark 8
get_msg:
 .endif
 .if WIN1_FIX == 6
 mov si,offset msg
 push ds
 push si
 .else
 ptr msg
 .endif
 zero
 push ax
 push ax
 api 2,108
 .if TRACE && R6_PUMP
 mark 9
 .elseif TRACE
 cmp byte ptr [trace_loop],1
 jne got_msg
 mov byte ptr [trace_loop],2
 mark 9
got_msg:
 .endif
 or ax,ax
 jz exit
 .if TIMER_SERVICE
 /* Only the outer pump handles our timer; modal dialogs and synchronous
    file operations cannot run the clock consumer reentrantly. */
 mov ax,[msg+2]
 cmp ax,0x113
 jne not_tick
 mov dx,[main]
 cmp dx,[msg]
 jne not_tick
 cmp word ptr [msg+4],1
 jne not_tick
 call timer_tick
 jmp loop
not_tick:
 .endif
 .if WIN1_FIX == 6
 /* Native command EDIT: consume Return/Escape before TranslateMessage
    generates a character. Also accept directly queued WM_CHAR.
    Do not intercept multiline editor or other controls. */
 mov ax,[si+2]
 and al,0xfd /* WM_KEYDOWN (100h) or WM_CHAR (102h) */
 cmp ax,0x100
 jne dispatch_msg
 mov ax,[si]
 cmp ax,[edit_hwnd]
 jne native_preview_keys
 mov al,[si+4]
 cmp al,13
 je native_submit_key
 cmp al,27
 jne dispatch_msg
 call clear_edit
 jmp loop
native_submit_key:
 call submit_text
 jmp loop
native_preview_keys:
 /* Preserve read-only preview protection. */
 cmp byte ptr [mode],21
 jb dispatch_msg
 cmp ax,[preview_hwnd]
 jne dispatch_msg
 test byte ptr [si+2],2 /* WM_CHAR */
 jnz loop
 mov al,[si+4]
 sub al,0x21
 cmp al,7
 ja loop
 .else
 .if COMPACT_EDIT && !LINE_EDIT
 .if ROUNDTRIP_EDIT
 mov dl,[mode]
 cmp dl,20
 jb dialog_keys
 .else
 cmp byte ptr [mode],20
 jne dialog_keys
 .endif
 .if !TIMER_SERVICE
 mov ax,[msg+2]
 .endif
 .if ROUNDTRIP_EDIT
 /* Win2 lacks EM_SETREADONLY. Block direct editing keys in large-file
    preview; keep native mouse/arrow/page scrolling and dialog navigation. */
 /* The preceding cmp dl,20 / jb dialog_keys leaves ZF intact. */
 je editor_keys
 mov dx,[msg]
 cmp dx,[preview_hwnd]
 jne editor_keys
 cmp ax,0x102
 je loop
 cmp ax,0x100
 jne editor_keys
 mov dx,[msg+4]
 cmp dx,9
 je dialog_keys
 cmp dx,27
 je dialog_keys
 cmp dx,0x21
 jb loop
 cmp dx,0x28
 ja loop
editor_keys:
 .endif
 cmp ax,0x102
 je dispatch_msg
 cmp ax,0x100
 jne dialog_keys
 cmp word ptr [msg+4],27
 jne dispatch_msg
dialog_keys:
 .endif
 .if WIN1_FIX >= 2
 .if WIN1_FIX == 7 || R6_PUMP
 mov ax,[msg+2]
 .endif
 /* Only keyboard navigation needs IsDialogMessage. Native mouse/menu
    dispatch must reach the Windows 1 window procedure directly. */
 cmp ax,0x100
 jne dispatch_msg
 .endif
 push word ptr [main]
 ptr msg
 .if R7_JOURNAL
 mark 22
 .endif
 api 2,90
 .if R7_JOURNAL
 mark 23
 .endif
 or ax,ax
 jnz loop
 .endif
dispatch_msg:
 .if R6_PUMP
 mark 19
 .endif
 .if WIN1_FIX == 6
 push ds
 push si
 .else
 ptr msg
 .endif
 api 2,113
 .if R6_PUMP
 mark 20
 .endif
 .if WIN1_FIX == 6
 push ds
 push si
 .else
 ptr msg
 .endif
 api 2,114
 .if R6_PUMP
 mark 21
 .endif
 jmp loop
exit:
 .if TIMER_SERVICE
 push word ptr [main]
 p 1
 api 2,12 /* KillTimer */
 .endif
 mov ax,[font_handle]
 or ax,ax
 jz no_font_cleanup
 push ax
 api 3,69
no_font_cleanup:
exit_dos:
 .if APPEARANCE
 mov ax,[area_brush]
 or ax,ax
 jz no_color_cleanup
 push ax
 api 3,69 /* DeleteObject */
no_color_cleanup:
 .endif
 .if WIN1_FIX == 6
 mov ax,0x4c00
 .else
 mov ax,0x4c00
 .endif
 int 0x21

dlgproc:
 .if WIN1_FIX != 6
 inc bp
 .endif
 push bp
 mov bp,sp
 push ds
 .if WIN1_FIX == 6
 push ss
 pop ds
 .else
 mov ds,ax
 .endif
 cld
 push si
 push di
 /* Command handlers tail-return through one callback success continuation.
    Ordinary near service calls still use their own return addresses. */
 p "offset return_true"
 .if TRACE && WIN1_FIX != 7 && !R6_PUMP
 cmp byte ptr [trace_callback],0
 jne got_callback
 mov byte ptr [trace_callback],1
 mark 10
got_callback:
 .endif
 mov ax,[bp+12]
 .if TEXT_MODE
 cmp byte ptr [editing],0
 je main_msg
 mov bx,[bp+14]
 cmp bx,[main]
 jne text_msg
 /* Do not let a posted browser refresh or command overwrite the editor scratch. */
 cmp ax,0x450
 je true
 cmp ax,0x111
 je true
 cmp ax,0x10
 je true
 .endif
main_msg:
 .if WIN1_FIX == 6
 cmp ax,5 /* WM_SIZE: before mode-specific command dispatch */
 je native_resize
 .endif
 .if CLIPBOARD_MENU
 /* Clipboard menu IDs equal the native EDIT message numbers. */
 cmp ax,0x111
 jne no_clipboard
 mov bx,[bp+10]
 cmp bh,3
 jne no_clipboard
 cmp bl,2
 ja no_clipboard
 xchg ax,bx
 mov cx,4
 cmp byte ptr [mode],20
 jb clipboard_send
 mov cl,9
 je clipboard_send
 cmp al,1 /* read-only preview permits Copy only */
 je clipboard_send
 ret
clipboard_send:
 xor bx,bx
 xor dx,dx
 jmp item_message
no_clipboard:
 .endif
 .if APPEARANCE
 cmp ax,0x19 /* WM_CTLCOLOR */
 jne no_control_color
 jmp area_color
no_control_color:
 .endif
 .if VIEW_ONLY
 cmp byte ptr [mode],20
 jne view_normal
 cmp ax,0x450
 je true
 cmp ax,0x111
 jne view_normal
 mov ax,[bp+10]
 cmp ax,20
 je refresh
 cmp ax,2
 je refresh
 cmp ax,1
 je refresh
 ret /* callback success continuation */
view_normal:
 .endif
 .if WIN1_FIX == 6 && LEAN_UX == 63
 cmp ax,0x111
 je native_command_msg
 cmp ax,0x10
 je native_close_msg
 cmp ax,2
 je quit
 jmp false
native_close_msg:
 cmp byte ptr [mode],20
 jae compact_back
 jmp shutdown
native_command_msg:
 mov ax,[bp+10]
 cmp byte ptr [mode],20
 jb native_normal_command
 or ah,ah
 jnz ignore_command
 cmp al,28
 je compact_go
 cmp al,24
 je compact_save
 cmp al,25
 je compact_back
 cmp al,20
 jne ignore_command
compact_back:
 jmp edit_back
compact_go:
 cmp byte ptr [mode],21
 jne ignore_command
 jmp preview_next
compact_save:
 jmp edit_save
native_normal_command:
 .else
 .if COMPACT_EDIT
 cmp byte ptr [mode],20
 .if ROUNDTRIP_EDIT
 jb normal_msg
 .else
 jne normal_msg
 .endif
 cmp ax,0x111
 je edit_command
 .if WIN1_FIX != 6
 cmp ax,0x450
 jne edit_not_refresh
 ret /* callback success continuation */
edit_not_refresh:
 .endif
 cmp ax,0x10
 jne normal_msg
 jmp compact_back
edit_command:
 mov ax,[bp+10]
 .if FREEMEM
 cmp ax,22
 je live_memory_command
 .endif
 .if LINE_EDIT
 cmp ax,7
 jne line_not_list
 cmp word ptr [bp+8],2
 je line_select
 ret /* callback success continuation */
line_not_list:
 cmp ax,21
 je edit_save
 cmp ax,1
 je line_apply
 .else
 .if MARKED_DEST
 cmp ax,28 /* Editor > Next page */
 je compact_go
 .else
 cmp ax,1
 .if ROUNDTRIP_EDIT
 je compact_go
 .else
 je compact_save
 .endif
 .endif
 cmp ax,24 /* Editor > Save */
 je compact_save
 .endif
 .if WIN1_FIX != 6
 cmp ax,2
 je compact_back
 .endif
 .if !LINE_EDIT
 cmp ax,25 /* Editor > Exit editor */
 je compact_back
 .endif
 cmp ax,20
 jne ignore_command
compact_back:
 jmp edit_back
 .if !LINE_EDIT
 .if ROUNDTRIP_EDIT
compact_go:
 .if MARKED_DEST
 cmp byte ptr [mode],21
 jne ignore_command
 .else
 cmp byte ptr [mode],20
 je compact_save
 .endif
 jmp preview_next
 .endif
compact_save:
 jmp edit_save
 .endif
normal_msg:
 .endif
 .if WIN1_FIX != 6
 cmp ax,0x110
 je init_main
 .endif
 .if WIN1_FIX != 6
 cmp ax,0x450
 je refresh
 .endif
 .if !NO_RESIZE
 cmp ax,5
 je resize
 .endif
 cmp ax,0x10
 je shutdown
 cmp ax,2
 je quit
 cmp ax,0x111
 jne ignore_command
 mov ax,[bp+10]
 .endif /* native lean callback dispatch */
 .if SWITCH_COLUMNS
 cmp ax,7
 je column_notice
 cmp ax,30
 jne dispatch
 cmp byte ptr [columns_on],0
 je ignore_command
column_notice:
 mov bx,[bp+8]
 dec bx
 cmp bx,1
 ja ignore_command
column_selected:
 cmp ax,[active_list]
 je column_notification
 push ax
 mov ax,0x406 /* LB_SETCURSEL(-1) on old column */
 mov bx,-1
 xor dx,dx
 call list_message
 pop ax
 mov [active_list],ax
column_notification:
 .elseif DUAL_PANE
 cmp ax,7
 je pane_notice
 cmp ax,30
 jne dispatch
pane_notice:
 mov bx,[bp+8]
 dec bx
 cmp bx,1
 ja ignore_command
pane_notify:
 cmp ax,[active_list]
 je pane_notify_done
 call pane_swap
 cmp byte ptr [valid_list],0
 je refresh
pane_notify_done:
 .else
 cmp ax,7
 jne dispatch
 .endif
 mov ax,[bp+8]
 dec ax
 jz list_change
 dec ax
 jz list_open
ignore_command: /* shared near branch to false */
 jmp false
list_open:
 mov al,10
 cbw
dispatch:
 .if LEAN_UX & 4
 mov dl,ah
 and dl,0xf8
 cmp dl,((lean_keys-native_class_data+16)/256)
 jne lean_normal_dispatch
 jmp lean_program
lean_normal_dispatch:
 .endif
 .if MENU_SERVICE
 cmp ax,32
 je filter_all
 cmp ax,40
 jb normal_dispatch
 cmp ax,48
 jb configured_action
normal_dispatch:
 .endif
 .if FILE_OPS && COMPACT_EDIT && !LINE_EDIT
 .if WIN1_FIX != 6
 cmp ax,1
 je submit
 .endif
 .if WIN1_FIX != 6
 cmp ax,2
 je cancel_input
 .endif
 sub ax,10
 .if LEAN_UX & 1
 cmp ax,13
 .else
 cmp ax,17
 .endif
 ja false
 xchg ax,bx
 shl bx,1
 jmp word ptr cs:[bx+commands]
commands:
 .word open_item,run_prompt
 .if DOS_MASK & 1
 .word rename_item
 .else
 .word true
 .endif
 .if DOS_MASK & 2
 .word delete_item
 .else
 .word true
 .endif
 .if DOS_MASK & 4
 .word mkdir_item
 .else
 .word true
 .endif
 .if DOS_MASK & 8
 .word copy_item
 .else
 .word true
 .endif
 .if WIN1_FIX == 6 && LEAN_UX == 63
 .word refresh,false,shutdown,toggle_details,edit_open
 .else
 .word refresh,minimize,shutdown,toggle_details,edit_open
 .endif
 .if LEAN_UX & 1
 .word move_item,rmdir_item,filter_prompt
 .else
 .word false
 .if FREEMEM
 .word live_memory_command
 .else
 .word false
 .endif
 .if DUAL_PANE
 .word other_pane
 .elseif SWITCH_COLUMNS
 .word switch_columns
 .elseif MARKED_DEST && !NO_DEST
 .word mark_destination
 .else
 .word false
 .endif
 .word false,false
 .if DOS_MASK & 1
 .word move_item
 .else
 .word false
 .endif
 .if DOS_MASK & 16
 .word rmdir_item
 .else
 .word false
 .endif
 .endif /* original command table */
 .else
 .if FREEMEM
 cmp ax,22
 je live_memory_command
 .endif
 .if SWITCH_COLUMNS
 cmp ax,23
 je switch_columns
 .elseif DUAL_PANE
 cmp ax,23
 je other_pane
 .endif
 .if DOS_MASK & 1
 cmp ax,26
 je move_item
 .endif
 .if DOS_MASK & 16
 cmp ax,27
 je rmdir_item
 .endif
 cmp ax,1
 je submit
 cmp ax,2
 je cancel_input
 sub ax,10
 .if COMPACT_EDIT || TEXT_MODE || INI_EDIT || VIEW_ONLY
 cmp ax,10
 .else
 cmp ax,9
 .endif
 ja false
 xchg ax,bx
 shl bx,1
 jmp word ptr cs:[bx+commands]
commands:
 .word open_item,run_prompt
 .if DOS_MASK & 1
 .word rename_item
 .else
 .word true
 .endif
 .if DOS_MASK & 2
 .word delete_item
 .else
 .word true
 .endif
 .if DOS_MASK & 4
 .word mkdir_item
 .else
 .word true
 .endif
 .if DOS_MASK & 8
 .word copy_item
 .else
 .word true
 .endif
 .word refresh,minimize,shutdown,toggle_details
 .if COMPACT_EDIT
 .word edit_open
 .elseif TEXT_MODE
 .word text_open
 .elseif INI_EDIT
 .word ini_prompt
 .elseif VIEW_ONLY
 .word view_open

 .endif

 .endif
 .if FREEMEM
live_memory_command:
 call sample_caption
 .endif
true:
 ret
return_true:
 .if WIN1_FIX == 6
 xor ax,ax
 cwd
 jmp native_epilogue
 .else
 mov ax,1
 jmp callback_epilogue
 .endif
false:
 .if WIN1_FIX == 6
 pop ax
 push word ptr [bp+14]
 push word ptr [bp+12]
 push word ptr [bp+10]
 push word ptr [bp+8]
 push word ptr [bp+6]
 api 2,107 /* DefWindowProc: preserve full DX:AX return */
 .if APPEARANCE
 jmp native_epilogue
 .endif
 .else
 xor ax,ax
 .endif
 .if WIN1_FIX != 6 || APPEARANCE
done:
 add sp,2 /* discard success continuation on explicit false/brush return */
 .endif
callback_epilogue:
 .if WIN1_FIX != 6 || APPEARANCE
 cwd
 .endif
native_epilogue:
 cld
 pop di
 pop si
 pop ds
 pop bp
 .if WIN1_FIX != 6
 dec bp
 .endif
 retf 10

 .if SWITCH_COLUMNS
switch_columns:
 xor byte ptr [columns_on],1
 call layout_window
 mov byte ptr [active_list],7
 call focus_list
 jmp refresh
/* One directory and one enumeration. Split the sorted list into two halves
   using only the early native listbox messages. Each pane scrolls vertically.
   Move from the end: add first, delete second, so memory failure retains rows. */
refresh_columns:
 mov byte ptr [active_list],30
 mov ax,0x405 /* LB_RESETCONTENT */
 xor bx,bx
 xor dx,dx
 call list_message
 mov dx,0
 cmp byte ptr [columns_on],0
 je column_visibility
 mov dx,5
column_visibility:
 call show_list
 mov byte ptr [active_list],7
 ret
split_columns:
 cmp byte ptr [columns_on],0
 je split_done
 mov ax,0x40c /* LB_GETCOUNT */
 xor bx,bx
 xor dx,dx
 call list_message
 cmp ax,1
 jle split_done
 mov si,ax
 shr ax,1
 mov di,ax
split_next:
 dec si
 mov ax,0x40a /* LB_GETTEXT */
 mov bx,si
 mov dx,offset source
 call list_message
 or ax,ax
 js split_done
 mov byte ptr [active_list],30
 mov ax,0x401 /* LB_ADDSTRING */
 xor bx,bx
 mov dx,offset source
 call list_message
 mov byte ptr [active_list],7
 or ax,ax
 js split_done
 mov ax,0x403 /* LB_DELETESTRING */
 mov bx,si
 xor dx,dx
 call list_message
 or ax,ax
 js split_done
 dec di
 jnz split_next
split_done:
 ret
 .endif
 .if DUAL_PANE
/* One active state block and one parked state block. Existing file routines
   keep their original addresses; switching exchanges an 84-byte RAM state block. */
other_pane:
 call pane_swap
 call focus_list
 cmp byte ptr [valid_list],0
 je refresh
 ret /* callback success continuation */
pane_swap:
 call reset_mode
 mov ax,0x406 /* LB_SETCURSEL(-1): clear inactive selection */
 mov bx,-1
 xor dx,dx
 call list_message
 xor byte ptr [active_list],25 /* 7 XOR 30 */
 mov si,offset path
 mov di,offset other_path
 mov cx,(other_path-path)/2
 cld
pane_swap_word:
 lodsw
 xchg ax,[di]
 mov [si-2],ax
 inc di
 inc di
 loop pane_swap_word
 /* First visit starts in the other pane's cached directory, not whatever
    DOS drive a launched application happened to leave current. */
 cmp byte ptr [path],0
 jne pane_swap_done
 /* LODSW loop ends with SI=other_path. */
 mov di,offset path
 call copy_z
pane_swap_done:
 ret
 .endif
toggle_details:
 .if WIN1_FIX == 6 && LEAN_UX == 63
 xor byte ptr [details],8
 push word ptr [view_menu]
 p 19
 mov al,[details] /* AH is zero from p 19 */
 push ax
 api 2,154 /* CheckMenuItem: MF_CHECKED=8, MF_BYCOMMAND=0 */
 .else
 xor byte ptr [details],1
 .endif
 jmp refresh
 .if WIN1_FIX != 6
init_main:
 mark 11
 mov ax,[bp+14]
 mov [main],ax
 .if WIN1_FIX == 5
 mov si,offset own_edit_specs
 call own_edit
 push ax
 mov si,offset own_preview_specs
 call own_edit
 mov [preview_hwnd],ax
 pop ax
 .elseif WIN1_FIX != 7
 mov ax,4
 call get_item
 .endif
 .if WIN1_FIX != 7
 mov [edit_hwnd],ax
 .endif
 .if !NO_RESIZE && STATS && ROUNDTRIP_EDIT && WIN1_FIX != 5
 call layout_get_rect
 cmp word ptr [layout_rect+6],16
 mov al,0
 adc al,0
 mov [layout_compact],al
 .endif
 .if ROUNDTRIP_EDIT && WIN1_FIX != 5 && WIN1_FIX != 7
 mov ax,9
 call get_item
 mov [preview_hwnd],ax
 .endif
 .if ALIGN_COLUMNS == 2
 mov ax,0x413 /* LB_SETTABSTOPS (Win16) */
 mov bx,1
 mov dx,offset tab_width
 call list_message
 .if DUAL_PANE
 xor byte ptr [active_list],25
 mov ax,0x413
 mov bx,1
 mov dx,offset tab_width
 call list_message
 xor byte ptr [active_list],25
 .endif
 .endif
 .if MULTI_COLUMNS
 mov ax,0x416 /* native multicolumn, Win3 experimental only */
 mov bx,216
 xor dx,dx
 call list_message
 .endif
 mark 12
 .if !MANUAL_REFRESH
 push word ptr [main]
 p 0x450
 zero
 push ax
 push ax
 api 2,110
 mark 13
 .endif
 .if WIN1_FIX == 7
 jmp false /* select focus ourselves after explicit child creation */
 .else
 ret /* callback success continuation */
 .endif
 .if WIN1_FIX == 7
own_edits_init:
 mov si,offset own_edit_specs
 call own_edit
 mov [edit_hwnd],ax
 mov si,offset own_preview_specs
 call own_edit
 mov [preview_hwnd],ax
 ret
 .endif
 .if WIN1_FIX == 5 || WIN1_FIX == 7
/* App-owned native EDIT, NULL creation text,
   then SetWindowText. Keep dialog IDs and native styles unchanged. */
own_edit:
 cld
 push cs
 p "offset edit_class"
 zero
 push ax
 .if NO_RESIZE
 mov cx,6
 .else
 mov cx,2
 .endif
own_edit_arg:
 .byte 0x2e
 lodsw
 push ax
 loop own_edit_arg
 .if !NO_RESIZE
 /* Visible child receives actual geometry before normal event dispatch. */
 zero
 push ax
 p 100
 p 14
 .endif
 push word ptr [main]
 .byte 0x2e
 lodsw
 push ax
 push word ptr [inst]
 zero
 push ax
 api 2,41 /* CreateWindow */
 or ax,ax
 jz own_edit_done
 push ax /* preserve HWND across text initialization */
 mov dx,offset empty
 call native_set_text
 pop ax
own_edit_done:
 ret
edit_class: .asciz "EDIT"
 .if NO_RESIZE
 .if R8_PLACE
/* Match the observed Win1 dialog base units (2 px horizontally, 1.5 vertically).
   This is a fixed-screen diagnostic, not adaptive geometry. */
own_edit_specs: .word 0x5081,0x0080,76,121,368,19,4
 .elseif WIN1_FIX == 7
own_edit_specs: .word 0x5081,0x0080,62,104,294,14,4
 .else
own_edit_specs: .word 0x5081,0x0080,62,97,294,14,4
 .endif
 .if R8_PLACE
own_preview_specs: .word 0x40a1,0x1044,4,22,500,96,9
 .else
own_preview_specs: .word 0x40a1,0x1044,4,18,396,76,9
 .endif
 .else
own_edit_specs: .word 0x5081,0x0080,4
own_preview_specs: .word 0x40a1,0x1044,9
 .endif
 .endif
 .endif /* dialog-only initialization */
 .if WIN1_FIX == 6
 .include "service_native.inc"
 .include "service_imports.inc"
 .endif
 .if !NO_RESIZE
resize:
 mark 14
 cmp word ptr [edit_hwnd],0
 je resize_invalid
 cmp word ptr [bp+10],1 /* minimized */
 jne layout_window
resize_invalid:
 jmp false
 .include "service_layout.inc"
 .endif
quit:
 zero
 api 2,6
 ret /* callback success continuation */
 .if WIN1_FIX != 6 || LEAN_UX != 63
minimize:
 mov ax,[main]
 mov dx,2
 jmp show_window /* tail call */
 .endif
 .if SWITCH_COLUMNS || (COMPACT_EDIT && !LINE_EDIT)
 .if SWITCH_COLUMNS
show_list:
 mov ax,[active_list]
 .endif
show_item:
 .if WIN1_FIX == 6
 call get_item /* native cached HWND lookup preserves DX */
 .else
 push dx
 call get_item
 pop dx
 .endif
 .endif
show_window:
 push ax
 push dx
 api 2,42
 ret
shutdown:
 mov dx,offset shutdown_text
 .if COMPACT_EDIT
 call confirm_caption
 .else
 mov si,offset caption
 mov bx,0x24
 call message_box
 .endif
 cmp ax,6
 jne shutdown_done
 api 2,2 /* OldExitWindows: no arguments */
shutdown_done: /* shared near branch to true */
 ret /* callback success continuation */
 .include "service_browser.inc"
/* Copy ASCIIZ including NUL; leave DI at NUL for string appending. */
 .if LEAN_UX & 32
copy_input_z:
 mov di,offset input
 .endif
copy_z:
 /* Every consumer copies between DS buffers; no dependency on ES. */
 lodsb
 mov [di],al
 inc di
 or al,al
 jnz copy_z
 dec di /* keep existing caller contract: DI points at NUL */
 ret
 .if COMPACT_EDIT && (MENU_SERVICE || (DOS_MASK & 16)) && !(LEAN_UX & 32)
/* Cache command and editor temp path use the same terminated copy. */
copy_input_z:
 mov di,offset input
 jmp copy_z
 .endif
set_dta:
 mov dx,offset dta
dta_call:
 mov ah,0x1a
 int 0x21
 ret
restore_dta:
 push ds
 lds dx,[old_dta]
 call dta_call
 pop ds
 ret
 .include "service_format.inc"
/* Resident command bar: File/Run only changes mode/focus, no DOS calls. */
run_prompt:
 call reset_mode
 jmp focus_input
filter_prompt:
 mov si,offset filter_text
 mov di,17
 jmp begin_input
 .if WIN1_FIX != 6
cancel_input:
 call reset_mode
 jmp focus_list
 .endif
 .if DOS_MASK & 1
rename_item:
 mov si,offset rename_text
 mov di,12
 jmp file_prompt
move_item:
 .if DUAL_PANE
 call pane_destination
 jc fail_ops
 mov byte ptr [moving],1
 jmp move_target
 .else
 mov si,offset move_text
 mov di,16
 jmp file_prompt
 .endif
 .endif
 .if MARKED_DEST && !NO_DEST
/* Resident Set Destination prompt, mode 17. No DOS drive changes. */
mark_destination:
 mov si,offset dest_text
 mov di,17
 jmp begin_input
 .endif
 .if LEAN_UX & 32
copy_item:
 mov si,offset copy_text
 mov di,15
 .endif
 .if DOS_MASK & (1|8)
file_prompt:
 push si
 call reset_mode
 call selected_file_only
 pop si
 jc true_ops
 jmp begin_input
 .endif
 .if DOS_MASK & 1
rename_go:
 call restore_name
 jc fail_ops
 .if LEAN_UX & 32
 xor al,al
 jmp set_moving
move_go:
 call restore_path
 jc fail_ops
 mov al,1
set_moving:
 mov [moving],al
 .else
 mov byte ptr [moving],0
 .if !DUAL_PANE
 jmp move_target
move_go:
 call restore_path
 jc fail_ops
 mov byte ptr [moving],1
 .endif
 .endif
move_target:
 mov dx,offset source
 mov di,offset input
 call rename_pair
 jnc file_op_result
 cmp byte ptr [moving],0
 je fail_ops
 cmp ax,17 /* cross-device only; other failures must not fall back */
 jne fail_ops
 jmp copy_transfer
 .endif
rename_pair:
 push es
 push ds
 pop es
 mov ah,0x56
 int 0x21
 pop es
 ret
 .if FILE_OPS
true_ops:
 ret /* callback success continuation */
fail_ops:
 jmp failed
 .if DOS_MASK & 2
delete_item:
 call reset_file_selected
 jc true_ops
 mov dx,offset source
 mov ah,0x41
 jmp remove_path
 .endif
 .if DOS_MASK & 16
rmdir_item:
 call reset_restore
 jc fail_ops
 call selected
 jc true_ops
 or ax,ax
 jz true_ops /* directory only */
 mov si,offset source
 call copy_input_z
 /* DlgDirSelect can return a trailing backslash. Strip it, then accept
    only a literal local directory component, never drive/root/parent. */
 /* selected() already guarantees source is nonempty. */
 cmp byte ptr [di-1],0x5c
 jne rmdir_validate
 mov [di-1],al /* copy_z returned AL=0 */
rmdir_validate:
 mov bx,12
 call validate_common
 jc fail_ops
 mov dx,offset input
 mov ah,0x3a
 .endif
 .if DOS_MASK & (2|16)
remove_path:
 push dx
 push ax
 mov si,offset remove_text
 call confirm_box
 cmp ax,6
 jne remove_cancel
 call restore
 pop ax
 pop dx
 jc fail_ops
 int 0x21
 jmp file_op_result
remove_cancel:
 pop ax
 pop dx
 ret
 .endif
 .if DOS_MASK & 4
mkdir_item:
 mov si,offset mkdir_text
 mov di,14
 jmp begin_input
mkdir_go:
 call restore_name
 jc fail_ops
 mov dx,offset input
 mov ah,0x39
 int 0x21
 .endif
file_op_result:
 jc fail_ops
 .if DUAL_PANE
 mov byte ptr [other_valid],0
 .endif
 jmp refresh
/* One validator, mode-specific policy: 12-byte literal or 63-byte path. */
restore_name:
 .if DUAL_PANE
 call restore
 mov bx,12
 jc bad_name
 .else
 mov bx,12
 .if (DOS_MASK & (1|8))
 jmp restore_validate
restore_path:
 mov bx,63
restore_validate:
 .endif
 push bx
 call restore
 pop bx
 jc bad_name
 .endif
validate_common:
 mov si,offset input
/* Shared filter/path/name validator. BL = length limit; BH = wildcard mode.
   Filter permits wildcard characters, but never a directory/drive separator. */
validate_chars:
 xor cx,cx
check_char:
 lodsb
 or al,al
 jz check_end
 cmp al,33
 jb bad_name
 .if MENU_SERVICE || LEAN_UX & 4
 or bh,bh
 jnz common_chars
literal_chars:
 .endif
 cmp al,'*'
 je bad_name
 cmp al,'?'
 je bad_name
common_chars:
 cmp al,'/'
 je bad_name
 cmp al,0x5c
 je check_path_char
 cmp al,':'
 jne check_next
check_colon:
 cmp cx,1
 jne bad_name
check_path_char:
 cmp bx,63
 jne bad_name
check_next:
 inc cx
 cmp cl,bl
 jbe check_char
bad_name:
 stc
 ret
check_end:
 jcxz bad_name
 .if MENU_SERVICE || LEAN_UX & 4
 or bh,bh
 jnz name_ok
 .endif
 cmp bx,12
 jne path_end
 cmp byte ptr [input],'.'
 je bad_name
 jmp name_ok
path_end:
 .if MARKED_DEST && !NO_DEST
 cmp byte ptr [mode],17
 je name_ok
 .endif
 mov al,[si-2]
 cmp al,0x5c
 je bad_name
 cmp al,':'
 je bad_name
 cmp al,'.'
 je bad_name
name_ok:
 clc
 ret
 .elseif MENU_SERVICE
/* Stage-one filter-only policy. No literal file path consumer yet. */
validate_chars:
 xor cx,cx
filter_char:
 lodsb
 or al,al
 jz filter_end
 cmp al,33
 jb filter_invalid
 cmp al,127
 jae filter_invalid
 cmp al,'/'
 je filter_invalid
 cmp al,':'
 je filter_invalid
 cmp al,0x5c
 je filter_invalid
 inc cx
 cmp cx,12
 jbe filter_char
filter_invalid:
 stc
 ret
filter_end:
 jcxz filter_invalid
 clc
 ret
 .endif
 .if TEXT_MODE
/* A second native dialog reuses the existing instance thunk, scratch buffer,
   text getter/setter, message-box and non-overwriting copy services. */
text_open:
 call reset_file_selected
 jc text_ret
 mov dx,offset source
 mov ax,0x3d00
 int 0x21
 jc text_fail
 mov bx,ax
 push bx
 call read_buffer
 pop bx
 push ax
 pushf
 call close_handle
 popf
 pop cx
 jc text_fail
 cmp cx,8191
 jae text_fail
 mov [text_length],cx
 mov si,offset buffer
text_scan:
 jcxz text_loaded
 lodsb
 cmp al,9
 je text_char
 cmp al,13
 je text_cr
 cmp al,32
 jb text_fail
 cmp al,127
 jae text_fail
text_char:
 loop text_scan
 jmp text_loaded
text_cr:
 dec cx
 jz text_fail
 lodsb
 cmp al,10
 jne text_fail
 jmp text_char
text_loaded:
 mov byte ptr [si],0
 mov byte ptr [editing],1
 push word ptr [inst]
 zero
 p 2
 push word ptr [main]
 push word ptr [cb+2]
 push word ptr [cb]
 api 2,87 /* DialogBox */
 mov byte ptr [editing],0
 cmp ax,-1
 je text_fail
 cmp ax,1
 je text_refresh
text_ret:
 ret /* callback success continuation */
text_refresh:
 jmp refresh
text_fail:
 jmp failed
text_msg:
 cmp ax,0x110
 je text_init
 cmp ax,0x10
 je text_back
 cmp ax,0x111
 jne text_false
 mov ax,[bp+10]
 cmp ax,2
 je text_back
 .if TEXT_MODE == 2 || COMPACT_EDIT
 cmp ax,1
 je text_save
 .endif
text_false:
 jmp false
text_init:
 mov ax,[bp+14]
 mov si,9
 mov dx,offset buffer
 call set_text_window
 mov bx,[bp+14]
 mov ax,9
 mov dx,offset buffer
 mov cx,8192
 call get_text_window
 cmp ax,[text_length]
 je text_ret
 mov ax,-1
 jmp text_end
text_back:
 .if TEXT_MODE == 2 || COMPACT_EDIT
 mov dx,offset discard_text
 mov si,offset caption
 mov bx,0x24
 call text_message
 cmp ax,6
 jne text_ret
 .endif
 xor ax,ax
text_end:
 push word ptr [bp+14]
 push ax
 api 2,88 /* EndDialog */
 jmp text_ret
 .if TEXT_MODE == 2 || COMPACT_EDIT
/* Save As only: the source and every existing destination are untouched.
   DOS 2 fallback is the same no-overwrite strategy as Copy. */
text_save:
 mov bx,[bp+14]
 mov ax,4
 mov dx,offset input
 mov cx,128
 call get_text_window
 or ax,ax
 jz text_ret
 call restore_path
 jc text_save_error
 mov bx,[bp+14]
 mov ax,9
 mov dx,offset buffer
 mov cx,8192
 call get_text_window
 cmp ax,8191
 jae text_save_error
 push ax
 call create_new
 pop cx
 jc text_save_error
 mov [dst_handle],ax
 call write_buffer
 jc text_abort
 cmp ax,cx
 jne text_abort
 mov bx,[dst_handle]
 call close_handle
 jc text_remove
 mov ax,1
 jmp text_end
text_abort:
 mov bx,[dst_handle]
 call close_handle
text_remove:
 mov dx,offset input
 mov ah,0x41
 int 0x21
text_save_error:
 mov dx,offset error_text
 mov si,offset caption
 mov bx,0x30
 call text_message
 jmp text_ret
text_message:
 mov ax,[bp+14]
 jmp message_window
 .endif
 .endif

 .include "service_editor.inc"
 .if VIEW_ONLY
/* Read-only preview: existing browser listbox, native vertical scroll.
   Do not sort the inserted lines or enable file operations in preview. */
view_open:
 call reset_file_selected
 jc view_return
 mov dx,offset source
 mov ax,0x3d00
 int 0x21
 jc view_error
 mov bx,ax
 push bx
 call read_buffer
 pop bx
 pushf
 push ax
 call close_handle
 pop cx
 popf
 jc view_error
 cmp cx,8192
 jb view_length
 dec cx
view_length:
 mov si,offset buffer
 add cx,si
 mov bx,cx
 mov byte ptr [bx],0
 mov byte ptr [mode],20
 mov ax,0x405
 xor bx,bx
 xor dx,dx
 call list_message
view_line:
 mov di,si
view_char:
 lodsb
 or al,al
 jz view_add
 cmp al,13
 je view_add
 cmp al,10
 jne view_char
view_add:
 mov byte ptr [si-1],0
 push ax
 mov ax,0x402
 mov bx,-1
 mov dx,di
 call list_message
 or ax,ax
 js view_add_error
 pop ax
 or al,al
 jz view_done
 cmp al,13
 jne view_line
 cmp byte ptr [si],10
 jne view_line
 inc si
 jmp view_line
view_done:
 mov dx,offset source
 call set_header
 mov dx,offset view_label
 call set_label
view_return:
 ret /* callback success continuation */
view_add_error:
 pop ax
view_error:
 jmp failed
 .endif

/* Copy to a new file, possibly on another drive. DOS 2 compatible.
   Refuse existing destination, verify missing-file DOS code, never truncate.
   Synchronous 8K buffer; delete partial output on error. */
 .if (DOS_MASK & 8) && !DUAL_PANE && !(LEAN_UX & 32)
copy_item:
 mov si,offset copy_text
 mov di,15
 jmp file_prompt
 .endif
 .if DUAL_PANE && (DOS_MASK & (1|8))
pane_destination:
 call reset_file_selected
 jc pane_destination_ret
 cmp byte ptr [other_valid],1
 jne pane_destination_bad
 mov si,offset other_path
 call copy_input_z
 cmp byte ptr [di-1],0x5c
 je pane_append
 mov byte ptr [di],0x5c
 inc di
pane_append:
 mov si,offset source
 call copy_z
 mov bx,63
 jmp validate_common
pane_destination_bad:
 stc
pane_destination_ret:
 ret
 .endif
 .if DOS_MASK & (1|8)
 .if !DUAL_PANE && (DOS_MASK & 8)
copy_go:
 call restore_path
 jc copy_start_error
 .endif
 .if DOS_MASK & 8
 .if DUAL_PANE
copy_item:
 call pane_destination
 jc fail_ops
 .endif
copy_target:
 .if DOS_MASK & 1
 mov byte ptr [moving],0
 .endif
 .endif
copy_transfer:
 .if CAP_STATUS
 mov dx,offset copying_title
 call set_caption
 .endif
 .if COMPACT_EDIT
 call open_source
 .else
 mov dx,offset source
 mov ax,0x3d00
 int 0x21
 .endif
 jnc copy_source_open
copy_start_error:
 jmp failed
copy_source_open:
 mov [src_handle],ax
copy_create:
 call create_new
 jc close_source_error
copy_created:
 mov [dst_handle],ax
copy_loop:
 mov bx,[src_handle]
 .if COMPACT_EDIT
 cmp bx,-1
 jne copy_disk_read
 mov ax,[edit_length]
 jmp copy_write
copy_disk_read:
 .endif
 .if TEXT_MODE || COMPACT_EDIT || VIEW_ONLY
 call read_buffer
 .else
 mov dx,offset buffer
 mov cx,8192
 mov ah,0x3f
 int 0x21
 .endif
 jc copy_abort
 or ax,ax
 jz copy_done
copy_write:
 xchg ax,cx
 .if TEXT_MODE == 2 || COMPACT_EDIT
 call write_buffer
 .else
 mov bx,[dst_handle]
 mov dx,offset buffer
 mov ah,0x40
 int 0x21
 .endif
 jc copy_abort
 cmp ax,cx
 jne copy_abort
 .if COMPACT_EDIT
 cmp word ptr [src_handle],-1
 jne copy_loop
 .else
 jmp copy_loop
 .endif
copy_done:
 call close_destination
 jc copy_remove
 mov bx,[src_handle]
 .if COMPACT_EDIT
 cmp bx,-1
 je edit_commit
 .endif
 call close_handle
 jc failed /* source retained on close failure */
 .if DOS_MASK & 1
 cmp byte ptr [moving],0
 je copy_refresh
 call restore /* never delete a relative name in a changed DOS directory */
 jc failed
 mov dx,offset source
 mov ah,0x41
 int 0x21
 jc failed /* destination complete, source retained */
copy_refresh:
 .endif
 .if FILE_OPS
 jmp refresh
 .else
 jmp refresh
 .endif
copy_abort:
 call close_destination
copy_remove:
 mov dx,offset input
 mov ah,0x41
 int 0x21
close_source_error:
 mov bx,[src_handle]
 .if COMPACT_EDIT
 cmp bx,-1
 je failed
 .endif
 call close_handle
 .else
/* RAM-to-file transfer consumer: same create/write/close/rename primitives,
   without a disk-to-disk loop until Copy is enabled. */
copy_create:
 call create_new
 jc failed
 mov [dst_handle],ax
 mov cx,[edit_length]
 call write_buffer
 jc copy_abort
 cmp ax,cx
 jne copy_abort
 call close_destination
 jc copy_remove
 jmp edit_commit
copy_abort:
 call close_destination
copy_remove:
 mov dx,offset input
 mov ah,0x41
 int 0x21
 .endif
failed:
 .if DUAL_PANE
 mov byte ptr [startup_split],2
 .endif
 .if CAP_STATUS
 call idle_caption
 .endif
 mov dx,offset error_text
 mov si,offset caption
 mov bx,0x30
 jmp message_box /* tail call */
/* Keep transfer success and failure exits next to the loop so the 8086
   assembler can use short conditional branches. */
 .include "service_io.inc"
 .if MENU_SERVICE
 .include "service_menu.inc"
 .endif
 .if MENU_SERVICE || EDIT_PATTERNS || APPEARANCE
 .include "service_profile.inc"
 .endif
 .if EDIT_PATTERNS || APPEARANCE
 .include "service_preferences.inc"
 .endif
close_destination:
 mov bx,[dst_handle]
 jmp close_handle
 .if COMPACT_EDIT
confirm_caption:
 mov si,offset caption
confirm_box:
 mov bx,0x24
 .endif
message_box:
 .if TEXT_MODE == 2
 mov ax,[main]
message_window:
 push ax
 .else
 push word ptr [main]
 .endif
 push ds
 push dx
 push ds
 push si
 push bx
 api 2,1
 ret
/* No modal prompt. The same edit/label handles command operations. */
reset_file_selected:
 call reset_restore
 jc file_only_ret
selected_file_only:
 call selected
 jc file_only_ret
 neg ax /* CF iff AX was nonzero; callers consume CF only. */
file_only_ret:
 ret
 .if FILE_OPS
begin_input:
 mov [mode],di
 mov dx,si
 call set_label_clear
 .if MARKED_DEST && !NO_DEST
 mov al,[mode]
 sub al,15
 cmp al,1
 ja begin_focus
 mov si,offset marked_path
 cmp byte ptr [si],0
 je begin_focus
 mov di,offset input
 call copy_z
 cmp byte ptr [di-1],0x5c
 je marked_append
 mov byte ptr [di],0x5c
 inc di
marked_append:
 mov si,offset source
 call copy_z
 /* Existing submit validator caps destination paths at 63 bytes. */
 cmp di,offset input+63
 ja begin_focus
 mov dx,offset input
 mov si,4
 call set_text
begin_focus:
 .endif
 jmp focus_input /* tail call */
 .endif
set_label_clear:
 call set_label
clear_edit:
 .if WIN1_FIX == 6
 mov ax,[edit_hwnd]
 mov dx,offset empty
 jmp native_set_text
 .else
 mov si,4
 mov dx,offset empty
 jmp set_text
 .endif
set_label:
 .if WIN1_FIX == 6
 mov ax,[native_handles+6]
 jmp native_set_text
 .else
 mov si,3
 jmp set_text
 .endif
 .if ((COMPACT_EDIT && !LINE_EDIT) || FREEMEM) && !MARKED_DEST
set_button:
 mov si,1
 jmp set_text
 .endif
 .if (STATS && !DUAL_PANE) || COMPACT_EDIT || VIEW_ONLY
set_header:
 .if WIN1_FIX == 6
 mov ax,[native_handles+16]
 jmp native_set_text
 .elseif DUAL_PANE
 mov si,[active_list]
 inc si
 .else
 mov si,8
 .endif
 .endif
 .if WIN1_FIX != 6
set_text:
 .if !TEXT_MODE
 mov cx,si
 mov ax,0x0c /* WM_SETTEXT */
 xor bx,bx
 jmp item_message
 .else
 .if TEXT_MODE
 mov ax,[main]
set_text_window:
 push ax
 .else
 push word ptr [main]
 .endif
 push si
 push ds
 push dx
 api 2,92
 ret
 .endif
 .endif /* legacy set_text */
focus_list:
 .if WIN1_FIX == 6
 mov ax,[native_handles+14]
 jmp set_focus
 .elseif DUAL_PANE || SWITCH_COLUMNS
 mov ax,[active_list]
 .else
 mov ax,7
 .endif
 .if WIN1_FIX != 6
focus_item:
 call get_item
 jmp set_focus
 .endif
focus_input:
 mov ax,[edit_hwnd]
set_focus:
 push ax
 api 2,22
 ret
get_item:
 .if WIN1_FIX == 6
 xchg ax,bx
 shl bx,1
 mov ax,[bx+native_handles]
 .else
 push word ptr [main]
 push ax
 api 2,91
 .endif
 ret
list_change:
reset_mode:
 xor ax,ax
 xchg ax,[mode]
 or ax,ax
 jz reset_done
 mov dx,offset run_text
 .if LEAN_UX & 1
 jmp set_label_clear
 .else
 call set_label_clear
 .endif
reset_done:
 ret
 .if WIN1_FIX != 6
submit:
 /* Legacy dialog default button submission. */
 api 2,23
 push ax
 .if DUAL_PANE || SWITCH_COLUMNS
 mov ax,[active_list]
 .else
 mov ax,7
 .endif
 call get_item
 pop dx
 cmp ax,dx
 je open_item
 .if SWITCH_COLUMNS
 cmp byte ptr [columns_on],0
 je submit_text
 push dx
 mov ax,[active_list]
 xor ax,25
 call get_item
 pop dx
 cmp ax,dx
 jne submit_text
 xor byte ptr [active_list],25
 jmp open_item
 .elseif DUAL_PANE
 push dx
 mov ax,[active_list]
 xor ax,25
 call get_item
 pop dx
 cmp ax,dx
 jne submit_text
 call pane_swap
 cmp byte ptr [valid_list],0
 je refresh
 jmp open_item
 .endif
 .endif /* old dialog submission */
submit_text:
 mov ax,4
 mov dx,offset input
 mov cx,128
 call get_text
 .if MARKED_DEST && !NO_DEST
 cmp byte ptr [mode],17
 je set_destination_go
 .endif
 or ax,ax
 jz submit_done
 .if INI_EDIT
 cmp byte ptr [mode],20
 jne regular_submit
 cmp ax,127
 jae failed
 jmp ini_go
regular_submit:
 .endif
 .if FILE_OPS
 mov di,[mode]
 call reset_mode
  .if LEAN_UX & 1
 sub di,12
 cmp di,5
 ja lean_submit_launch
 shl di,1
 jmp word ptr cs:[di+lean_submit_table]
lean_submit_table:
 .word rename_go,launch_failed,mkdir_go,copy_go,move_go,filter_go
lean_submit_launch:
 .else
 .if DOS_MASK & 1
 cmp di,12
 je rename_go
 .if !DUAL_PANE
 cmp di,16
 je move_go
 .endif
 .endif
 .if DOS_MASK & 4
 cmp di,14
 je mkdir_go
 .endif
 .if (DOS_MASK & 8) && !DUAL_PANE
 cmp di,15
 je copy_go
 .endif
 .endif
 .else
 call reset_mode
 .endif

 .if LEAN_UX & 4
 jmp launch_input
/* Menu command IDs are the immutable offsets of enumerated INI keys. */
lean_program:
 xchg ax,di
 call reset_mode
 mov dx,di
 mov bx,ds
 mov si,offset input
 mov cx,128
 call lean_profile
 or ax,ax
 jz submit_done
 cmp ax,127
 jae launch_failed
 test di,0x400
 jnz filter_go
 .endif
launch_input:
 call restore
 jc launch_failed
 mov si,offset input
 call exec_legacy
 jc launch_failed
submit_done: /* shared near branch to true */
 ret /* callback success continuation */
launch_failed:
 jmp failed
filter_go:
 mov bx,0x010c
 call validate_common
 jc launch_failed
 mov di,offset filter_pattern
 mov si,offset input
 call copy_z
 jmp refresh
 .if MARKED_DEST && !NO_DEST
set_destination_go:
 /* Empty input clears the cache. Otherwise require an absolute DOS path. */
 mov si,offset input
 or ax,ax
 jz destination_store
 mov al,[si]
 and al,0xdf
 sub al,'A'
 cmp al,25
 ja destination_invalid
 cmp word ptr [si+1],0x5c3a
 jne destination_invalid
 mov bx,63
 call validate_common
 jc destination_invalid
 mov si,offset input
destination_store:
 mov di,offset marked_path
 call copy_z
 jmp reset_mode
destination_invalid:
 jmp failed
 .endif
get_text:
 .if !TEXT_MODE
 mov bx,cx
 xchg ax,cx
 mov ax,0x0d /* WM_GETTEXT */
 jmp item_message
 .else
 .if TEXT_MODE
 mov bx,[main]
get_text_window:
 push bx
 .else
 push word ptr [main]
 .endif
 push ax
 push ds
 push dx
 push cx
 api 2,93
 ret
 .endif
 .if INI_EDIT
/* Narrow WIN.INI experiment; no editor, no file IO. Explicit confirmation.
   Syntax section/key=value, no deletion or NULL arguments. */
ini_prompt:
 mov si,offset ini_text
 mov di,20
 jmp begin_input
ini_go:
 /* Confirm writes while the complete original string is still intact. */
 mov si,offset input
 .if INI_READ
ini_check_write:
 lodsb
 or al,al
 jz ini_parse
 cmp al,'='
 jne ini_check_write
 .endif
 mov dx,offset input
 mov si,offset ini_write_text
 mov bx,0x24
 call message_box
 cmp ax,6
 jne ini_done
ini_parse:
 mov si,offset input
 mov ah,'/'
 call ini_split
 jc ini_bad
 mov bx,si
 mov ah,'='
 call ini_split
 .if INI_READ
 jc ini_read_value
 .else
 jc ini_bad
 .endif
 push ds
 p "offset input"
 push ds
 push bx
 push ds
 push si
 api 1,59 /* WriteProfileString */
 or ax,ax
 jz ini_bad
ini_done:
 jmp reset_mode /* tail call */
 .if INI_READ
ini_read_value:
 /* A missing '=' is a query. Reject control characters/empty keys. */
 or al,al
 jnz ini_bad
 cmp byte ptr [bx],0
 je ini_bad
 push ds
 p "offset input"
 push ds
 push bx
 ptr ini_missing
 ptr buffer
 p 128
 api 1,58 /* GetProfileString */
 cmp ax,127
 jae ini_bad
 mov dx,offset buffer
 mov si,offset caption
 xor bx,bx
 jmp message_box /* tail call */
 .endif
ini_bad:
 jmp failed
ini_split:
 mov dx,si
ini_char:
 lodsb
 cmp al,32
 jb ini_invalid
 cmp al,ah
 jne ini_char
 dec si
 cmp si,dx
 je ini_invalid
 mov byte ptr [si],0
 inc si
 clc
 ret
ini_invalid:
 stc
 ret
 .endif
/* Native Win1/2 launch: DOS EXEC intercepted by Windows.
   SI points at an ASCIIZ command, with explicit DOS filename or path.
   Split first token, preserve the DOS command-tail leading space, CR terminate.
   FCB1's first WORD=2 signals a Win16 show command. */
exec_legacy:
 /* Terminal command handler service: callback epilogue preserves SI/DI. */
 push es
exec_skip:
 lodsb
 or al,al
 jz exec_invalid
 cmp al,' '
 jbe exec_skip
 dec si
 mov dx,si
exec_scan:
 lodsb
 cmp al,' '
 ja exec_scan
exec_extension:
 /* SI is one past the first token. Reject non-EXE before DOS EXEC.
    Fold only ASCII letter case; preserve the original path and tail. */
 lea bx,[si-6]
 cmp bx,dx
 jb exec_invalid
 mov ax,[bx+1]
 or ah,0x20
 cmp ax,0x652e /* .E/.e; do not fold the dot */
 jne exec_invalid
 mov ax,[bx+3]
 or ax,0x2020
 cmp ax,0x6578 /* XE, case insensitive */
 jne exec_invalid
 dec si
 /* All callers supply bounded 128-byte ASCIIZ source/input. The
    validated EXE token consumes >=5 bytes, so the tail is <=122. */
 mov di,offset exec_tail+1
 call copy_z
 mov ax,di
 sub ax,offset exec_tail+1
 mov [exec_tail],al
 mov byte ptr [di],13
 mov [bx+5],ah /* bounded tail length <=122, AH=0 */
 jmp exec_call
exec_invalid:
 stc
 pop es
 ret
exec_call:
 .if CAP_STATUS
 push dx
 mov dx,offset loading_title
 call set_caption
 pop dx
 .endif
 /* Keep command pointer across USER calls; system cursor only, no assets. */
 push dx
 zero
 push ax
 p 32514
 api 2,173 /* LoadCursor(NULL, IDC_WAIT) */
 or ax,ax
 jz no_wait_cursor
 call change_cursor
 jmp saved_cursor
no_wait_cursor:
 dec ax /* AX was zero: -1 sentinel, do not restore cursor */
saved_cursor:
 pop dx
 push ax
 push ds
 pop es
 mov bx,offset exec_block
 mov [bx+4],ds
 mov [bx+8],ds
 mov [bx+12],ds
 mov ax,0x4b00
 push ds
 push bp
 int 0x21
 pop bp
 pop ds
 /* Preserve DOS success/failure across SetCursor. */
 pop ax /* POP does not alter DOS flags. */
 pushf
 cmp ax,-1
 je cursor_restored
 call change_cursor
cursor_restored:
 .if CAP_STATUS
 call idle_caption
 .endif
 popf
exec_return:
 pop es
 ret
change_cursor:
 push ax
 api 2,69 /* SetCursor, returns prior cursor */
 ret
 .include "service_timer.inc"
 .if TRACE && R6_PUMP
/* Last checkpoint + little endian MSG.message. Rewrite and close each record.
   Limit writes to 255; preserves registers and flags. Scratch DOS drive only. */
trace:
 pushf
 .if R7_JOURNAL
 cmp word ptr [msg+2],0x200 /* ignore mouse motion */
 je trace_return
 cmp word ptr [msg+2],0xa0 /* nonclient mouse motion */
 je trace_return
 .endif
 cmp byte ptr [trace_budget],0
 je trace_return
 dec byte ptr [trace_budget]
 push ax
 push bx
 push cx
 push dx
 push si
 push di
 push bp
 push es
 push ds
 mov [trace_record],al
 mov ax,[msg+2]
 mov [trace_record+1],ax
 mov dx,offset trace_path_data
 .if R7_JOURNAL
 cmp byte ptr [trace_record],'H'
 jne trace_append
 xor cx,cx
 mov ah,0x3c
 int 0x21
 jmp trace_opened
trace_append:
 mov ax,0x3d01
 int 0x21
trace_opened:
 jc trace_restore
 mov bx,ax
 mov ax,0x4202
 xor cx,cx
 xor dx,dx
 int 0x21
 jc trace_close_r7
 .else
 xor cx,cx
 mov ah,0x3c
 int 0x21
 jc trace_restore
 mov bx,ax
 .endif
 mov dx,offset trace_record
 mov cx,3
 mov ah,0x40
 int 0x21
 .if R7_JOURNAL
trace_close_r7:
 .endif
 mov ah,0x3e
 int 0x21
trace_restore:
 pop ds
 pop es
 pop bp
 pop di
 pop si
 pop dx
 pop cx
 pop bx
 pop ax
trace_return:
 popf
 ret
 .elseif TRACE
/* Diagnostics only. Preserve registers/flags. Close each checkpoint so DOS
   can recover it after a reboot. 64-event cap avoids infinite disk writes. */
trace_init:
 pushf
 push ax
 push bx
 push cx
 push dx
 push si
 push di
 push bp
 push es
 push ds
 push cs
 pop ds
 mov dx,offset trace_path
 xor cx,cx
 mov ah,0x3c
 int 0x21
 jc trace_init_done
 mov bx,ax
 call close_handle
trace_init_done:
 pop ds
 pop es
 pop bp
 pop di
 pop si
 pop dx
 pop cx
 pop bx
 pop ax
 popf
 ret
trace:
 pushf
 cmp byte ptr [trace_budget],0
 je trace_return
 dec byte ptr [trace_budget]
 push ax
 push bx
 push cx
 push dx
 push si
 push di
 push bp
 push ds
 push es
 push cs
 pop ds
 push si
 mov dx,offset trace_path
 mov ax,0x3d01
 int 0x21
 jc trace_open_failed
 mov bx,ax
 xor cx,cx
 xor dx,dx
 mov ax,0x4202
 int 0x21
 pop dx
 jc trace_close
 mov cx,1
 mov ah,0x40
 int 0x21
trace_close:
 call close_handle
 jmp trace_restore
trace_open_failed:
 pop si
trace_restore:
 pop es
 pop ds
 pop bp
 pop di
 pop si
 pop dx
 pop cx
 pop bx
 pop ax
trace_return:
 popf
 ret
trace_path: .asciz "\\NSBOOT.LOG"
trace_letters: .ascii "ABCDEFGHIJKLMNOPQRS"
 .endif
.data
 .word 0,0,5,0,0,0,0,0
 .if WIN1_FIX == 6
native_class_data: .asciz "NS"
native_static: .asciz "STATIC"
native_list: .asciz "LISTBOX"
native_edit: .asciz "EDIT"


 .endif
 .if TRACE
 .if R6_PUMP
trace_budget: .byte 255
trace_path_data: .asciz "\\NSBOOT.LOG"
trace_record: .byte 0,0,0
 .else
trace_budget: .byte 64
 .endif
trace_loop: .byte 0
trace_callback: .byte 0
 .endif
 .if ALIGN_COLUMNS == 2
tab_width: .word 56
 .endif
caption:
 .if MARKED_DEST
 .if NO_DEST
 .if LEAN_UX & 32
 .asciz "NowShell b62"
 .elseif LEAN_UX & 8
 .asciz "NowShell b54"
 .elseif LEAN_UX
 .asciz "NowShell b53"
 .else
 .asciz "NowShell b52"
 .endif
 .else
 .asciz "NowShell b51"
 .endif
 .else
 .asciz "NowShell b48"
 .endif
 .if CAP_STATUS
reading_title: .asciz "Reading..."
loading_title: .asciz "Loading..."
 .if FILE_OPS
copying_title: .asciz "Copying..."
 .endif
 .endif
shutdown_text: .asciz "Exit?"
 .if DOS_MASK & (2|16)
remove_text: .asciz "Remove?"
 .endif
error_text: .asciz "Err"
native_command:
run_text: .asciz ">"
 .if MARKED_DEST && !NO_DEST
dest_text: .asciz "Dest:"
 .endif
 .if VIEW_ONLY
view_label: .asciz "Preview:"
 .endif
 .if TEXT_MODE == 2 || COMPACT_EDIT
discard_text:
 .if LEAN_UX & 8
 .asciz "Discard?"
 .else
 .asciz "Discard edits?"
 .endif
 .endif
 .if COMPACT_EDIT
 .if LINE_EDIT
edit_label: .asciz "Line:"
 .else
 .if MARKED_DEST
preview_label: .asciz " [RO]"
 .else
edit_label:
save_button: .asciz "Save"
 .if ROUNDTRIP_EDIT
next_button: .asciz "Next"
exit_button: .asciz "Exit"
preview_label: .asciz "Read only:"
 .endif
 .if !FREEMEM
go_button: .asciz "Go"
 .endif
 .endif /* !MARKED_DEST */
 .endif
backup_name: .asciz "NS.BAK"
temp_name: .asciz "NS.TMP"
 .endif
 .if INI_EDIT
ini_text: .asciz "INI:"
ini_write_text: .asciz "Write WIN.INI?"
 .if INI_READ
ini_missing: .asciz "(not set)"
 .endif
 .endif
 .if DOS_MASK & 1
rename_text:
 .if MARKED_DEST
 .asciz "Name"
 .else
 .asciz "Rename to:"
 .endif
 .if !DUAL_PANE
move_text: .asciz "Move"
 .endif
 .endif
 .if DOS_MASK & 4
mkdir_text:
 .if MARKED_DEST
 .asciz "Dir"
 .else
 .asciz "Directory:"
 .endif
 .endif
 .if DOS_MASK & 8 && !DUAL_PANE
copy_text: .asciz "Copy"
 .endif
filter_text: .asciz "Mask"
 .if MENU_SERVICE
filter_section: .asciz "NowShell.Filters"
program_section: .asciz "NowShell.Programs"
menu_key: .asciz "1"
 .endif
 .if LEAN_UX & 4
lean_section: .asciz "NowShell.Run"
lean_patterns: .asciz "NowShell.Filters"
module_user: .asciz "USER"
module_kernel: .asciz "KERNEL"
module_gdi: .asciz "GDI"
font_section: .asciz "NowShell"
font_key: .asciz "Font"
 .if !(LEAN_UX & 32)
lean_key: .asciz "1"
 .endif
 .endif
 .if EDIT_PATTERNS || APPEARANCE
preferences_section: .asciz "NowShell"
 .endif
 .if EDIT_PATTERNS
patterns_key: .asciz "EditPatterns"
default_patterns: .asciz "*.TXT;*.LOG;*.CFG;*.INI"
 .endif
 .if APPEARANCE
colors_key: .asciz "Colors"
 .endif
 .if STATS
files_text: .ascii " Files"
stats_slash: .asciz " / "
free_text: .asciz " free"
 .endif
 .set empty,native_edit+4
exec_block: .word 0,exec_tail,0,exec_show,0,exec_fcb,0
exec_show: .word 2,1
filter_pattern: .asciz "*.*"
.space 9
.set wildcard,filter_pattern
 .if DUAL_PANE
active_list: .word 7
 .endif
 .if SWITCH_COLUMNS
active_list: .word 7
columns_on: .byte 0
 .endif
 .if WIN1_FIX == 6
native_wc: .space 26
 .if LEAN_UX == 63
view_menu: .space 2
font_version: .byte 0
font_handle: .word 0
 .endif
native_rect: .space 8
 .endif
inst: .word 0
main: .word 0
 .if SAFE_CALLBACK && WIN1_FIX != 6
cb: .word 0,0
 .endif
mode: .word 0
 .if WIN1_FIX == 6
native_handles: .space 20
.set preview_hwnd,native_handles+18
.set edit_hwnd,native_handles+8
 .else
edit_hwnd: .word 0
 .endif
 .if !NO_RESIZE
layout_rect: .space 8
 .if WIN1_FIX
layout_busy: .byte 0
 .endif
 .if STATS && ROUNDTRIP_EDIT
layout_compact: .byte 0
 .endif
 .endif
 .if DUAL_PANE
startup_split: .byte 0
 .else
valid_list: .byte 0
details: .byte 0
 .endif
 .if TEXT_MODE
editing: .byte 0
text_length: .word 0
 .endif
 .if DOS_MASK & (1|8)
src_handle: .word 0
 .endif
 .if DOS_MASK & 1
moving: .byte 0
 .endif
dst_handle: .word 0
msg: .space 18
exec_fcb: .space 37
exec_tail: .space 128
path: .space 80
 .if MARKED_DEST && !NO_DEST
marked_path: .space 80
 .endif
 .if DUAL_PANE
valid_list: .byte 0
details: .byte 0
active_filter: .space 2
other_path: .space 80
other_valid: .byte 0
other_details: .byte 0
other_filter: .space 2
 .endif
source: .space 128
spec: .space 128
input: .space 128
 .if COMPACT_EDIT
edit_length: .word 0
 .if LINE_EDIT
line_end: .word 0
line_count: .word 0
line_index: .word 0
line_bad: .byte 0
 .endif
 .endif
buffer: .space 8192
 .if TIMER_SERVICE
last_minute: .word 0
 .endif
 .if CAP_STATUS
capbuf: .space 48
 .if FREEMEM
mem_free: .space 4
 .endif
 .endif
/* Mutually exclusive with synchronous copy. No additional RAM allocation. */
.set dta,buffer
.set old_dta,buffer+44
.set row,buffer+48

.set file_count,buffer+256
.set total,buffer+258

 .if ROUNDTRIP_EDIT
roundtrip_buf: .space 8192
preview_pos: .space 4
 .if WIN1_FIX != 6
preview_hwnd: .space 2
 .endif
 .endif

 .if MENU_SERVICE
 .if !DUAL_PANE
active_filter: .space 2
 .endif
menu_values: .space 16
menu_cache: .space 1024
menu_root: .space 2
menu_popup: .space 2
 .endif

 .if EDIT_PATTERNS
edit_patterns: .space 128
 .endif
 .if APPEARANCE
area_brush: .word 0
area_fg: .long 0
area_bg: .long 0
 .endif


/* Startup-resolved fixed far-pointer slots, in uninitialised data. */
api_slot_2_1: .space 4
api_slot_2_2: .space 4
api_slot_2_6: .space 4
api_slot_2_22: .space 4
api_slot_2_33: .space 4
api_slot_2_37: .space 4
api_slot_2_41: .space 4
api_slot_2_42: .space 4
api_slot_2_56: .space 4
api_slot_2_57: .space 4
api_slot_2_69: .space 4
api_slot_2_99: .space 4
api_slot_2_100: .space 4
api_slot_2_101: .space 4
api_slot_2_107: .space 4
api_slot_2_108: .space 4
api_slot_2_113: .space 4
api_slot_2_114: .space 4
api_slot_2_150: .space 4
api_slot_2_153: .space 4
api_slot_2_154: .space 4
api_slot_2_159: .space 4
api_slot_2_173: .space 4
api_slot_2_174: .space 4
api_slot_1_3: .space 4
api_slot_1_25: .space 4
api_slot_1_58: .space 4
api_slot_3_57: .space 4
api_slot_3_69: .space 4

.if LEAN_UX & 4
 .balign 2048
lean_keys: .space 1024
lean_filter_keys: .space 1024
lean_keys_end:
.endif
