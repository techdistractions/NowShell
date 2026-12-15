/* Native EDIT; menu Save uses common Copy sink.
   A complete NS.TMP is written before original is renamed to NS.BAK. */
edit_open:
 call reset_file_selected
 jc edit_ret
edit_load_selected:
 xor ax,ax
 mov [bp+S_preview_pos],ax
 mov [bp+S_preview_pos+2],ax
 call preview_read
 jc edit_fail
 xchg ax,cx
 cmp cx,8191
 jae preview_full
 push cx
 call editor_set_count
 mov dx,offset roundtrip_buf
 call get_editor_into
 pop cx
 cmp ax,cx
 jne edit_fail
 push es
 push ds
 pop es
 mov si,offset buffer
 mov di,offset roundtrip_buf
 repe cmpsb
 pop es
 jne edit_fail
 mov byte ptr [bp+S_mode],20
edit_show:
 mov dx,5
 call edit_visibility
 mov dx,offset source
 /* Mark read-only pages without the redundant command row. */
 cmp byte ptr [bp+S_mode],20
 je lean_editor_header
 mov si,dx
 call copy_input_z
 mov si,offset preview_label
 call copy_z
 mov dx,offset input
lean_editor_header:
 call set_header
 mov ax,[bp+S_preview_hwnd]
 jmp set_focus
edit_ret:
 ret /* callback success continuation */
edit_fail:
 jmp failed
/* One visibility service for entering and leaving the editor. */
edit_visibility:
 /* One table-driven visibility walk for both browsers and their footers. */
 /* The two callers do not consume SI/DI after this service; the
    outer Win16 callback epilogue already restores them. */
 /* Dense handle array: preview, command edit, label, status, list, header. */
 push dx
 mov ax,[bp+S_preview_hwnd]
 call show_window
 pop di
 xor di,5
 mov si,offset native_handles+2
browser_visibility:
 lodsw
 mov dx,di
 call show_window
 cmp si,offset native_handles+10
 jb browser_visibility
 ret
edit_back:
 cmp byte ptr [bp+S_mode],20
 jne edit_close
 mov dx,offset discard_text
 call confirm_caption
 cmp al,6
 jne edit_ret
edit_close:
 xor dx,dx
 call edit_visibility
 jmp refresh
edit_save:
 cmp byte ptr [bp+S_mode],20
 jne edit_fail /* Never save any part of a large file. */
 call require_restore
 mov dx,offset source
 mov ax,0x4300
 int 0x21
 jc edit_fail
 test cl,1
 jnz edit_fail
 call get_editor
 cmp ax,8191
 jae edit_fail
 mov [bp+S_edit_length],ax
 /* Copy pipeline creates a new temp, never clobbers existing files. */
 mov si,offset temp_name
 call copy_input_z
 mov si,-1
 jmp copy_create
/* No open DOS handle between pages. Reopen and seek to the next byte.
   Modes 21 and 22 permanently disable Save until browsing resumes;
   mode 22 is the final page. Reserve two bytes and avoid splitting CRLF. */
preview_next:
 call require_restore
 call preview_read
 jc edit_fail
 xchg ax,cx
preview_load:
 mov al,22
 cmp cx,8191
 jb preview_size
preview_full:
 mov al,21
 mov cx,8190
 cmp byte ptr [buffer+8189],13
 jne preview_count
 dec cx
preview_count:
 add [bp+S_preview_pos],cx
 adc word ptr [bp+S_preview_pos+2],0
preview_size:
preview_text:
 mov [bp+S_mode],al
 call editor_set_count
 jmp edit_show
editor_set_count:
 mov bx,cx
 mov byte ptr [bx+buffer],0
editor_set_buffer:
 mov ax,[bp+S_preview_hwnd]
 mov dx,offset buffer
 jmp native_set_text
/* Shared editor/preview read path. DOS seek is also valid at offset 0. */
preview_read:
 call open_source
 jc preview_read_done
 xchg ax,bx
 mov dx,[bp+S_preview_pos]
 mov cx,[bp+S_preview_pos+2]
 mov ax,0x4200
 int 0x21
 jnc read_close
 call close_handle
 stc
preview_read_done:
 ret
get_editor:
 mov dx,offset buffer
get_editor_into:
 mov ax,9
 mov cx,8192
 jmp get_text
edit_commit:
 /* Keep original until the complete temporary file is installed. */
 mov dx,offset source
 mov di,offset backup_name
 call rename_pair
 jc edit_remove_temp
 mov dx,offset input
 mov di,offset source
 call rename_pair
 jc edit_rollback
 /* Only remove the backup we just created; never a pre-existing file. */
 mov dx,offset backup_name
 call unlink_path
 jmp edit_close
edit_rollback:
 mov dx,offset backup_name
 mov di,offset source
 call rename_pair
edit_remove_temp:
 jmp copy_remove

