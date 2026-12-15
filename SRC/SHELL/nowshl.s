/* NowShell b104 - file manager and shell. */
.intel_syntax noprefix
.code16
.arch i8086
/* BP is a compact state-page base in action services. The native callback
   retains a stack frame until it has copied its message arguments. */
.include "state_offsets.inc"
.macro api mod, ord, compact=0
 .if (\mod == 2 && \ord != 5) || \mod == 3 || (\mod == 1 && (\ord == 3 || \ord == 25 || \ord == 58))
 .if \compact
 lcall [bp+S_api_\mod\()_\ord]
 .else
 lcall [api_slot_\mod\()_\ord]
 .endif
 .else
api_site_\@:
 .byte 0x9a
 .word 0xffff, 0x8000 + (\mod * 4096) + \ord
 .endif
 .if !(\mod == 1 && \ord == 91) && !(\mod == 3 && \ord == 69) && !(\mod == 2 && (\ord == 2 || \ord == 6 || \ord == 107))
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
.text
.global start
start:
 api 1,91
 or ax,ax
 jz start_abort
 mov [inst],di

 zero
 api 1,30
 push word ptr [inst]

 api 2,5

 or ax,ax
 jz start_abort
 mov bp,offset state_page
 call resolve_user
 jc start_abort
 call native_start
native_started:
 or ax,ax
 jnz start_created
start_abort:
 jmp exit_dos
start_created:
 call refresh
 /* R23: native_start shows the parent before measuring it. */

 /* Let the normal native paint path run after the list is populated. */

loop:
 mov si,offset msg
 push ds
 push si
 zero
 push ax
 push ax
 api 2,108,1
 or ax,ax
 jnz message_ready
exit:
 mov ax,[bp+S_font_handle]
 or ax,ax
 jz no_font_cleanup
 push ax
 api 3,69,1
no_font_cleanup:
exit_dos:
 mov ax,0x4c00
 int 0x21


 .include "service_imports.inc"
message_ready:
 /* Native command EDIT: consume Return/Escape before TranslateMessage
    generates a character. Also accept directly queued WM_CHAR.
    Do not intercept multiline editor or other controls. */
 /* Native Win1 selection is not committed on mouse-down. Normalize the
    Ctrl click, but toggle only after dispatching its button-up. */
 mov ax,[si+2]
 sub ax,0x201
 cmp ax,2
 ja browser_keyboard
 mov ax,[si]
 cmp ax,[bp+S_native_handles+8]
 jne browser_passthrough
 test byte ptr [si+4],8
 jz browser_passthrough
 and byte ptr [si+4],0xf7
 cmp byte ptr [si+2],2
 je browser_mouse_tag
 and byte ptr [si+2],0xfd
browser_passthrough:
 jmp dispatch_msg
browser_mouse_tag:
 call dispatch_one
 jmp browser_tag_key
browser_keyboard:
 mov ax,[si+2]
 and al,0xfd /* WM_KEYDOWN (100h) or WM_CHAR (102h) */
 cmp ax,0x100
 jne browser_passthrough
 mov ax,[si]
 cmp ax,[bp+S_edit_hwnd]
 jne native_preview_keys
 mov al,[si+4]
 cmp al,13
 je native_submit_key
 cmp al,27
 jne browser_passthrough
 call clear_edit
 jmp loop
native_submit_key:
 call submit_text
 jmp loop
native_preview_keys:
 cmp ax,[bp+S_native_handles+8]
 jne native_preview_only
 mov al,[si+4]
 test al,0xdf /* VK_SPACE, WM_CHAR space or Ctrl+Space NUL */
 jz browser_tag_key
 test byte ptr [si+2],2
 jnz browser_passthrough
 mov bx,offset browser_keys
 mov cx,7
browser_key_search:
 cmp al,byte ptr cs:[bx]
 je browser_key_call
 add bx,3
 loop browser_key_search
 sub al,'A'
 cmp al,25
 ja browser_passthrough
 add al,'a'
 call letter_cycle
 jmp browser_again
browser_key_call:
 call word ptr cs:[bx+1]
 jmp browser_again
browser_keys:
 .byte 0x74
 .word copy_item
 .byte 0x2e
 .word delete_item
 .byte 13
 .word open_item
 .byte 8
 .word parent_dir
 .byte 27
 .word browser_clear_tags
 .byte 0x24
 .word browser_home
 .byte 0x23
 .word browser_end
browser_home:
 xor bx,bx
 jmp select_row
browser_end:
 mov al,0x0b
 call list_message
 xchg ax,bx
 dec bx
 jmp select_row
browser_tag_key:
 call tag_toggle
 jmp browser_again
browser_clear_tags:
 cmp word ptr [bp+S_tag_count],0
 jne browser_refresh_tags
 ret
browser_refresh_tags:
 jmp refresh
browser_again:
 jmp loop
native_preview_only:
 cmp ax,[bp+S_preview_hwnd]
 jne dispatch_msg
 cmp byte ptr [bp+S_mode],20
 jb dispatch_msg
 test byte ptr [si+2],2 /* WM_CHAR */
 jz preview_keydown
 /* Also accept directly queued control characters. */
 mov al,[si+4]
 cmp al,3
 je editor_key_copy
 cmp al,24
 je editor_key_cut
 cmp al,22
 je editor_key_paste
 jmp preview_plain_key
preview_keydown:
 /* Query native queued modifier state; do not read BIOS keyboard flags. */
 cmp word ptr [bp+S_api_2_106+2],0
 je preview_plain_key
 mov al,[si+4]
 sub al,0x2d
 cmp al,1
 ja preview_plain_key
 je editor_shift
 mov ax,0x11
 call editor_keystate
 js editor_key_copy
editor_shift:
 mov ax,0x10
 call editor_keystate
 jns preview_plain_key
 cmp byte ptr [si+4],0x2d
 je editor_key_paste
editor_key_cut:
 xor al,al
 jmp editor_key_send
editor_key_copy:
 mov al,1
 jmp editor_key_send
editor_key_paste:
 mov al,2
editor_key_send:
 cmp byte ptr [bp+S_mode],20
 je editor_send_allowed
 cmp al,1
 jne browser_again
editor_send_allowed:
 mov ah,3
 mov cx,9
 xor bx,bx
 xor dx,dx
 call item_message
 jmp browser_again
preview_plain_key:
 cmp byte ptr [bp+S_mode],21
 jb dispatch_msg
 test byte ptr [si+2],2
 jnz browser_again
 mov al,[si+4]
 sub al,0x21
 cmp al,7
 ja browser_again
dispatch_msg:
 call dispatch_one
 jmp loop
editor_keystate:
 push ax
 api 2,106,1 /* GetKeyState */
 or ax,ax
 ret
dispatch_one:
 push ds
 push si
 api 2,113,1
 push ds
 push si
 api 2,114,1
 ret
dlgproc:
 push bp
 mov bp,sp
 push ds
 push ss
 pop ds
 cld
 push si
 push di
 /* Command handlers tail-return through one callback success continuation.
    Ordinary near service calls still use their own return addresses. */
 p "offset return_true"
 mov ax,[bp+12]
main_msg:
 cmp ax,5 /* WM_SIZE: before mode-specific command dispatch */
 je native_resize
 cmp ax,0x111
 je native_command_msg
 cmp ax,0x10
 je native_close_msg
 cmp ax,2
 je quit
 jmp false
native_close_msg:
 mov bp,offset state_page
 cmp byte ptr [bp+S_mode],20
 jae compact_back
 jmp shutdown
native_command_msg:
 mov ax,[bp+10]
 mov dx,[bp+8]
 mov bp,offset state_page
 cmp byte ptr [bp+S_mode],20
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
 cmp byte ptr [bp+S_mode],21
 jne ignore_command
 jmp preview_next
compact_save:
 jmp edit_save
native_normal_command:
 cmp ax,7
 jne dispatch
 xchg ax,dx
 dec ax
 jz list_change
 dec ax
 jz list_open
ignore_command: /* shared near branch to false */
 jmp false
list_open:
 jmp open_item
dispatch:
 mov dl,ah
 and dl,0xf8
 cmp dl,((lean_keys-native_class_data+16)/256)
 jne lean_normal_dispatch
 jmp lean_program
lean_normal_dispatch:
 sub ax,10
 cmp ax,13
 ja false
 xchg ax,bx
 shl bx,1
 jmp word ptr cs:[bx+commands]
commands:
 .word open_item,run_prompt
 .word rename_item
 .word delete_item
 .word mkdir_item
 .word copy_item
 .word refresh,false,shutdown,toggle_details,edit_open
 .word move_item,rmdir_item,filter_prompt
true:
 ret
return_true:
 xor ax,ax
 cwd
 jmp native_epilogue
false:
 pop ax
 /* All false paths have only saved DI, SI, DS, BP on the stack.
    Recover the callback frame even when BP became the action base. */
 mov bp,sp
 lea si,[bp+20]
 mov cx,5
 std
callback_arg:
 lodsw
 push ax
 loop callback_arg
 cld
 api 2,107 /* DefWindowProc: preserve full DX:AX return */
callback_epilogue:
native_epilogue:
 cld
 pop di
 pop si
 pop ds
 pop bp
 retf 10

toggle_details:
 xor byte ptr [bp+S_details],8
 push word ptr [bp+S_view_menu]
 p 19
 mov al,[bp+S_details] /* AH is zero from p 19 */
 push ax
 api 2,154,1 /* CheckMenuItem: MF_CHECKED=8, MF_BYCOMMAND=0 */
 jmp refresh
 .include "service_native.inc"
quit:
 zero
 api 2,6
 ret /* callback success continuation */
show_item:
 /* Native callers supply a cached HWND directly. */
show_window:
 push ax
 push dx
 api 2,42,1
 ret
shutdown:
 mov dx,offset shutdown_text
 call confirm_caption
 cmp al,6
 jne shutdown_done
 api 2,2,1 /* OldExitWindows: no arguments */
shutdown_done: /* shared near branch to true */
 ret /* callback success continuation */
 .include "service_browser.inc"
/* No modal prompt. The same edit/label handles command operations. */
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
launch_input:
 call require_restore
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
submit_text:
 mov ax,4
 mov dx,offset input
 mov cx,128
 call get_text
 or ax,ax
 jz submit_done
 mov di,[bp+S_mode]
 call reset_mode
 sub di,12
 cmp di,5
 ja lean_submit_launch
 shl di,1
 jmp word ptr cs:[di+lean_submit_table]
lean_submit_table:
 .word rename_go,launch_failed,mkdir_go,copy_go,move_go,filter_go
lean_submit_launch:

 jmp launch_input
/* Menu command IDs are the immutable offsets of enumerated INI keys. */
run_prompt:
 call reset_mode
 jmp focus_input
filter_prompt:
 mov si,offset filter_text
 mov di,17
 jmp begin_input
rename_item:
 mov si,offset rename_text
 mov di,12
 jmp file_prompt
move_item:
 mov si,offset move_text
 mov di,16
 jmp file_prompt
copy_item:
 mov si,offset copy_text
 mov di,15
 cmp word ptr [bp+S_tag_count],0
 je file_prompt
 call reset_restore
 jc true_ops
 mov si,offset batch_copy_text
 jmp begin_input
file_prompt:
 push si
 call reset_file_selected
 pop si
 jc true_ops
 jmp begin_input
rename_go:
 call require_name
 xor al,al
 jmp set_moving
move_go:
 call require_path
 mov al,1
set_moving:
 mov [bp+S_moving],al
move_target:
 mov dx,offset source
 mov di,offset input
 call rename_pair
 jnc file_op_result
 cmp byte ptr [bp+S_moving],0
 je fail_ops
 cmp ax,17 /* cross-device only; other failures must not fall back */
 jne fail_ops
 jmp copy_transfer
rename_pair:
 push es
 push ds
 pop es
 mov ah,0x56
 int 0x21
 pop es
 ret
true_ops:
 ret /* callback success continuation */
fail_ops:
 jmp failed
delete_item:
 call require_reset_restore
 mov dx,offset batch_remove_text
 cmp word ptr [bp+S_tag_count],0
 jne delete_confirm
 call selected_file_only
 jc true_ops
 mov dx,offset remove_text
delete_confirm:
 call confirm_caption
 cmp al,6
 jne true_ops
 call require_restore
 cmp word ptr [bp+S_tag_count],0
 je delete_single
 call batch_begin
batch_delete_next:
 call require_tag
delete_single:
 call unlink_source
 jc fail_ops
 cmp word ptr [bp+S_batch_left],0
 jne batch_delete_next
 jmp file_op_result
rmdir_item:
 call require_reset_restore
 call selected
 jc true_ops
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
 mov dx,offset remove_text
 call confirm_caption
 cmp al,6
 jne true_ops
 call require_restore
 mov ah,0x3a
 jmp directory_op
mkdir_item:
 mov si,offset mkdir_text
 mov di,14
 jmp begin_input
mkdir_go:
 call require_name
 mov ah,0x39
directory_op:
 mov dx,offset input
 int 0x21
file_op_result:
 jc fail_ops
 jmp refresh
/* One validator, mode-specific policy: 12-byte literal or 63-byte path. */
copy_input_z:
 mov di,offset input
copy_z:
 /* Every consumer copies between DS buffers; no dependency on ES. */
 lodsb
 mov [di],al
 inc di
 or al,al
 jnz copy_z
 dec di /* keep existing caller contract: DI points at NUL */
 ret
begin_input:
 mov [bp+S_mode],di
 mov dx,si
 call set_label_clear
 jmp focus_input /* tail call */
set_label_clear:
 call set_label
clear_edit:
 mov ax,[bp+S_edit_hwnd]
 mov dx,offset empty
 jmp native_set_text
set_label:
 mov ax,[bp+S_native_handles+4]
 jmp native_set_text
set_header:
 mov ax,[bp+S_native_handles+10]
 jmp native_set_text
focus_list:
 mov ax,[bp+S_native_handles+8]
 jmp set_focus
focus_input:
 mov ax,[bp+S_edit_hwnd]
set_focus:
 push ax
 api 2,22,1
 ret
get_item:
list_change:
reset_mode:
 xor ax,ax
 xchg ax,[bp+S_mode]
 or ax,ax
 jz reset_done
 mov dx,offset run_text
 jmp set_label_clear
reset_done:
 ret
/* Resident command bar: File/Run only changes mode/focus, no DOS calls. */
unlink_source:
 mov dx,offset source
unlink_path:
 mov ah,0x41
 int 0x21
 ret
close_destination:
 mov bx,di
 jmp close_handle
get_text:
 mov bx,cx
 xchg ax,cx
 mov ax,0x0d /* WM_GETTEXT */
 jmp item_message
/* Copy to a new file, possibly on another drive. DOS 2 compatible.
   Refuse existing destination, verify missing-file DOS code, never truncate.
   Synchronous 8K buffer; delete partial output on error. */
copy_go:
 cmp word ptr [bp+S_tag_count],0
 je copy_one
 call require_restore
 mov si,offset input
 call copy_input_z /* find terminator in place; prefix stays intact */
 cmp di,offset input+49
 ja copy_start_error
 cmp byte ptr [di-1],0x5c
 je batch_append
 mov byte ptr [di],0x5c
 inc di
batch_append:
 mov [bp+S_batch_dest_end],di
 call batch_begin
batch_copy_next:
 call require_tag
 mov di,[bp+S_batch_dest_end]
 mov si,offset source
 call copy_z
copy_one:
 call require_path
copy_target:
 mov byte ptr [bp+S_moving],0
copy_transfer:
 call open_source
 jnc copy_source_open
copy_start_error:
 jmp failed
copy_source_open:
 xchg ax,si
copy_create:
 call create_new
 jc close_source_error
copy_created:
 xchg ax,di
copy_loop:
 mov bx,si
 cmp bx,-1
 jne copy_disk_read
 mov ax,[bp+S_edit_length]
 jmp copy_write
copy_disk_read:
 call read_buffer
 jc copy_abort
 or ax,ax
 jz copy_done
copy_write:
 xchg ax,cx
 call write_buffer
 jc copy_abort
 cmp ax,cx
 jne copy_abort
 cmp si,-1
 jne copy_loop
copy_done:
 call close_destination
 jc copy_remove
 mov bx,si
 cmp bx,-1
 je edit_commit
 call close_handle
 jc failed /* source retained on close failure */
 cmp byte ptr [bp+S_moving],0
 je copy_refresh
 call require_restore
 call unlink_source
 jc failed /* destination complete, source retained */
copy_refresh:
 cmp word ptr [bp+S_batch_left],0
 jne batch_copy_next
batch_copy_done:
 jmp refresh
copy_abort:
 call close_destination
copy_remove:
 mov dx,offset input
 call unlink_path
close_source_error:
 mov bx,si
 cmp bx,-1
 je failed
 call close_handle
failed:
 xor ax,ax
 mov [bp+S_batch_left],ax
 xchg ax,[bp+S_batch_index]
 or ax,ax
 jz failed_normal
 mov byte ptr [bp+S_valid_list],0
failed_normal:
 mov dx,offset error_text
 mov si,offset caption
 mov bx,0x30
 jmp message_box /* tail call */
/* Checked command-entry helpers. Only call from a tail-returning action
   with no outstanding local pushes. On failure discard this helper return
   and use the common failure exit; DOS error state never enters the action. */
require_reset_restore:
 call reset_mode
require_restore:
 call restore
 jmp require_result
require_name:
 call restore_name
 jmp require_result
require_path:
 call restore_path
 jmp require_result
require_tag:
 call next_tag
require_result:
 jc require_abort
 ret
require_abort:
 pop ax
 jmp failed

/* Keep transfer success and failure exits next to the loop so the 8086
   assembler can use short conditional branches. */
 .include "service_editor.inc"
confirm_caption:
 mov si,offset caption
confirm_box:
 mov bx,0x24
message_box:
 push word ptr [bp+S_main]
 push ds
 push dx
 push ds
 push si
 push bx
 api 2,1,1
 ret
/* Copy ASCIIZ including NUL; leave DI at NUL for string appending. */
restore_name:
 mov bx,12
 jmp restore_validate
restore_path:
 mov bx,63
restore_validate:
 push bx
 call restore
 pop bx
 jc bad_name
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
 or bh,bh
 jnz common_chars
literal_chars:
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
 or bh,bh
 jnz name_ok
 cmp bx,12
 jne path_end
 mov al,[input]
 jmp check_dot
path_end:
 mov al,[si-2]
 cmp al,0x5c
 je bad_name
 cmp al,':'
 je bad_name
check_dot:
 cmp al,'.'
 je bad_name
name_ok:
 clc
 ret

set_dta:
 mov dx,offset dta
dta_call:
 mov ah,0x1a
 int 0x21
 ret
restore_dta:
 push ds
 lds dx,[bp+S_old_dta]
 call dta_call
 pop ds
 ret
 .include "service_io.inc"
 .include "service_format.inc"

/* Native Win1/2 launch: DOS EXEC intercepted by Windows.
   SI points at an ASCIIZ command, with explicit DOS filename or path.
   Split first token, preserve the DOS command-tail leading space, CR terminate.
   FCB1's first WORD=2 signals a Win16 show command. */
reset_file_selected:
 call reset_restore
 jc file_only_ret
selected_file_only:
 call selected
 jc file_only_ret
 neg ax /* CF iff AX was nonzero; callers consume CF only. */
file_only_ret:
 ret
extension_kind:
 lea bx,[si-5]
 cmp bx,dx
 jbe exec_invalid
 cmp byte ptr [bx],'.'
 jne exec_invalid
 mov ax,[bx+1]
 or ax,0x2020
 mov ch,[bx+3]
 or ch,0x20
 clc
 ret
exec_invalid:
 stc
 ret
exec_legacy:
 /* Terminal command handler service: callback epilogue preserves SI/DI. */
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
 call extension_kind
 jc exec_invalid
 cmp ax,0x7865 /* ex */
 jne exec_invalid
 cmp ch,'e'
 jne exec_invalid
 dec si
 /* All callers supply bounded 128-byte ASCIIZ source/input. The
    validated EXE token consumes >=5 bytes, so the tail is <=122. */
 mov di,offset exec_tail+1
 call copy_z
 mov byte ptr [di],13
 xchg ax,di
 sub ax,offset exec_tail+1
 mov [exec_tail],al
 mov [bx+4],ah /* bounded tail length <=122, AH=0 */
 push es
exec_call:
 /* Keep command pointer across USER calls; system cursor only, no assets. */
 push dx
 zero
 push ax
 p 32514
 api 2,173,1 /* LoadCursor(NULL, IDC_WAIT) */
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
 popf
exec_return:
 pop es
 ret
change_cursor:
 push ax
 api 2,69,1 /* SetCursor, returns prior cursor */
 ret
.data
 .word 0,0,5,0,0,0,0,0
native_class_data: .asciz "NS"
native_static: .asciz "STATIC"
native_list: .asciz "LISTBOX"
native_edit: .asciz "EDIT"


caption:
 .asciz "NowShell b104"
shutdown_text: .asciz "Exit?"
remove_text: .asciz "Delete?"
batch_remove_text: .asciz "Delete tagged?"
batch_copy_text: .asciz "Copy Dir"
error_text: .asciz "Err"
native_command:
run_text: .asciz ">"
discard_text:
 .asciz "Discard?"
preview_label: .asciz " [RO]"
backup_name: .asciz "NS.BAK"
temp_name: .asciz "NS.TMP"
rename_text:
 .asciz "Name"
move_text: .asciz "Move"
 .set mkdir_text,batch_copy_text+5
copy_text: .asciz "Copy"
filter_text: .asciz "Mask"
parent_path: .asciz "..\\"
lean_section: .asciz "NowShell.Run"
lean_patterns: .asciz "NowShell.Filters"
module_user: .asciz "USER"
module_kernel: .asciz "KERNEL"
module_gdi: .asciz "GDI"
font_section: .asciz "NowShell"
font_key: .asciz "Font"
tagged_text: .asciz " tags / "
files_text: .ascii " Files"
stats_slash: .asciz " / "
free_text: .asciz " free"
 .set empty,native_edit+4
exec_block: .word 0,exec_tail,0,exec_show,0,exec_fcb,0
exec_show: .word 2,1
native_wc: .word 3,dlgproc,0,0,0,0,0,0,6,0,0,native_class_data,0
filter_pattern: .asciz "*.*"
.space 9
.set wildcard,filter_pattern
inst: .word 0
main: .word 0
/* Compact shared action state, zero-initialised by NE loader. */
/* Startup-resolved fixed far-pointer slots, in uninitialised data. */
api_slot_2_106: .space 4 /* Optional first USER import. */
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
state_page:
mode: .space 2
valid_list: .space 1
moving: .space 1
edit_length: .space 2
preview_pos: .space 4
tag_count: .space 2
batch_index: .space 2
batch_left: .space 2
batch_dest_end: .space 2
file_count: .space 2
total: .space 4
old_dta: .space 4
letter_best: .space 2
letter_origin: .space 2
letter_key: .space 1
native_handles: .space 12
.set preview_hwnd,native_handles
.set edit_hwnd,native_handles+2
view_menu: .space 2
font_version: .byte 0
font_handle: .word 0
native_rect: .space 8
details: .byte 0
/* Dedicated browser row and path scratch in the checked action page.
   Both fit in the existing 20K NE allocation (key-cache alignment). */
row: .space 64
path: .space 80
src_handle: .word 0
dst_handle: .word 0
msg: .space 18
/* Path buffers first; transfer buffer aligned without increasing DGROUP. */
source: .space 128
input: .space 128
spec: .space 128
exec_fcb: .space 37
exec_tail: .space 128
.balign 256
buffer: .space 8192
/* DOS search DTA shares the transfer buffer; display rows are separate. */
.set dta,buffer


roundtrip_buf: .space 8192
 .balign 2048
lean_keys: .space 1024
lean_filter_keys: .space 1024
lean_keys_end:
