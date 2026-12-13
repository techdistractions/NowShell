 .if COMPACT_EDIT
/* Native EDIT; menu Save (or Go in non-lean profiles) uses common Copy sink.
   A complete NS.TMP is written before original is renamed to NS.BAK. */
edit_open:
 call reset_file_selected
 .if ROUNDTRIP_EDIT
 jc edit_ret
 .else
 jc edit_ret
 .endif
 .if EDIT_PATTERNS || (LEAN_UX & 2)
edit_load_selected:
 .endif
 .if ROUNDTRIP_EDIT
 xor ax,ax
 mov [bp+S_preview_pos],ax
 mov [bp+S_preview_pos+2],ax
 call preview_read
 .else
 call open_source
 jc edit_fail
 xchg ax,bx
 call read_close
 .endif
 .if ROUNDTRIP_EDIT
 jc edit_fail
 .else
 jc edit_fail
 .endif
 xchg ax,cx
 cmp cx,8191
 .if ROUNDTRIP_EDIT
 jae preview_full
 .else
 jae edit_fail
 .endif
 .if ROUNDTRIP_EDIT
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
 .if LINE_EDIT
 jmp edit_show
 .endif
 .else
 mov si,offset buffer
 mov dx,cx
edit_scan:
 jcxz edit_loaded
 lodsb
 .if !LINE_EDIT
 cmp al,9
 je edit_next
 .endif
 cmp al,13
 je edit_cr
 cmp al,32
 jb edit_fail
 cmp al,127
 jae edit_fail
edit_next:
 loop edit_scan
 jmp edit_loaded
edit_cr:
 dec cx
 jz edit_fail
 lodsb
 cmp al,10
 jne edit_fail
 jmp edit_next
edit_loaded:
 mov byte ptr [si],0
 .endif
 .if LINE_EDIT
 mov [line_end],si
 /* Existing sorted browser listbox: explicit LB_INSERTSTRING bypasses
    sorting, unlike LB_ADDSTRING. Browser sorting stays unchanged. */
 mov byte ptr [bp+S_mode],20
 mov word ptr [line_index],-1
 mov word ptr [line_count],0
 mov byte ptr [line_bad],1
 mov al,0x5 /* LB_RESETCONTENT */
 xor bx,bx
 xor dx,dx
 call list_message
 mov si,offset buffer
line_fill:
 mov di,si
line_scan:
 mov al,[si]
 or al,al
 jz line_add
 cmp al,13
 je line_add
 inc si
 jmp line_scan
line_add:
 mov ax,si
 sub ax,di
 cmp ax,126
 ja edit_fail
 mov byte ptr [si],0
 mov bx,[line_count]
 mov dx,di
 mov al,0x2 /* LB_INSERTSTRING */
 call list_message
 cmp ax,[line_count]
 jne edit_fail
 inc word ptr [line_count]
 /* End of input is identified by the preserved read length. */
 cmp si,[line_end]
 je line_filled
 add si,2
 jmp line_fill
line_filled:
 mov byte ptr [line_bad],0
 mov dx,offset edit_label
 call set_label
 mov dx,offset source
 jmp set_header /* tail call */
line_select:
 cmp byte ptr [line_bad],0
 jne edit_fail
 cmp word ptr [line_index],-1
 jne edit_fail /* apply current line before selecting another */
 mov al,0x9
 xor bx,bx
 xor dx,dx
 call list_message
 or ax,ax
 js edit_fail
 mov [line_index],ax
 mov bx,ax
 mov al,0xa
 mov dx,offset input
 call list_message
 or ax,ax
 js line_broken
 mov si,4
 mov dx,offset input
 call set_text
 jmp focus_input /* tail call */
line_apply:
 cmp byte ptr [line_bad],0
 jne edit_fail
 mov bx,[line_index]
 cmp bx,-1
 je edit_fail
 mov ax,4
 mov dx,offset input
 mov cx,128
 call get_text
 cmp ax,127
 jae edit_fail
 /* Reject control characters: single-line ASCII only. */
 mov si,offset input
line_check:
 lodsb
 or al,al
 jz line_insert
 cmp al,32
 jb edit_fail
 cmp al,127
 jae edit_fail
 jmp line_check
line_insert:
 mov bx,[line_index]
 mov al,0x2
 mov dx,offset input
 call list_message
 cmp ax,[line_index]
 jne line_broken
 mov bx,[line_index]
 inc bx
 mov al,0x3 /* delete old line AFTER inserting replacement */
 xor dx,dx
 call list_message
 cmp ax,[line_count]
 jne line_broken
 mov word ptr [line_index],-1
 jmp clear_edit /* tail call */
line_broken:
 mov byte ptr [line_bad],1
 jmp edit_fail
 .else
 .if !ROUNDTRIP_EDIT
 push dx
 mov si,9
 mov dx,offset buffer
 call set_text
 call get_editor
 pop dx
 cmp ax,dx
 jne edit_fail
 .endif
 .if ROUNDTRIP_EDIT
 mov byte ptr [bp+S_mode],20
 .endif
edit_show:
 .if !ROUNDTRIP_EDIT
 mov byte ptr [bp+S_mode],20
 .endif
 .if TINY_EDIT
 mov dx,5
 call edit_visibility
 .else
 mov ax,7
 xor dx,dx
 call show_item
 mov ax,4
 xor dx,dx
 call show_item
 mov ax,9
 mov dx,5
 call show_item
 .endif
 mov dx,offset source
 .if MARKED_DEST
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
 .else
 call set_header
 .if ROUNDTRIP_EDIT
 /* Save/Next/Exit are consecutive five-byte ASCIIZ strings. */
 mov al,[bp+S_mode]
 mov ah,5
 mul ah
 add ax,offset save_button-100
 xchg ax,dx
 .else
 mov dx,offset save_button
 .endif
 call set_button
 mov dx,offset edit_label
 .if ROUNDTRIP_EDIT
 cmp byte ptr [bp+S_mode],20
 je editor_label_ready
 mov dx,offset preview_label
editor_label_ready:
 .endif
 call set_label
 .endif /* !MARKED_DEST */
 .if ROUNDTRIP_EDIT
 mov ax,[bp+S_preview_hwnd]
 jmp set_focus
 .else
 mov ax,9
 call focus_item
 .endif
 .endif
edit_ret:
 ret /* callback success continuation */
edit_fail:
 jmp failed
 .if !LINE_EDIT
 .if TINY_EDIT
/* One visibility service for entering and leaving the editor. */
edit_visibility:
 .if (DUAL_PANE && STATS && ROUNDTRIP_EDIT) || MARKED_DEST
 /* One table-driven visibility walk for both browsers and their footers. */
 /* The two callers do not consume SI/DI after this service; the
    outer Win16 callback epilogue already restores them. */
 .if WIN1_FIX == 6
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
 .else
 push dx
 mov ax,9
 call show_item
 pop di
 xor di,5
 mov si,offset browser_controls
browser_visibility:
 .byte 0x2e
 lodsb
 or al,al
 jz browser_visible_done
 cbw
 mov dx,di
 call show_item
 jmp browser_visibility
browser_visible_done:
 ret
browser_controls:
 .if MARKED_DEST
  .if WIN1_FIX == 6
 .byte 7,6,4,3,0
 .else
 .byte 7,6,4,3,1,0
 .endif
 .else
 .byte 7,30,6,29,4,0
 .endif
 .endif
 .else
 push dx
 mov ax,9
 call show_item
 pop dx
 xor dx,5
 push dx
 .if SWITCH_COLUMNS
 mov ax,7
 call show_item
 pop dx
 push dx
 cmp byte ptr [columns_on],0
 jne editor_right_show
 xor dx,dx
editor_right_show:
 mov ax,30
 call show_item
 .elseif DUAL_PANE
 mov ax,7
 call show_item
 pop dx
 push dx
 mov ax,30
 call show_item
 .else
 mov ax,7
 call show_item
 .endif
 .if STATS && ROUNDTRIP_EDIT
 pop dx
 push dx
 mov ax,6
 call show_item
 .if DUAL_PANE
 pop dx
 push dx
 mov ax,29
 call show_item
 .endif
 .endif
 pop dx
 mov ax,4
 jmp show_item
 .endif
 .endif
 .endif
edit_back:
 .if ROUNDTRIP_EDIT
 cmp byte ptr [bp+S_mode],20
 jne edit_close
 .endif
 mov dx,offset discard_text
 call confirm_caption
 cmp al,6
 jne edit_ret
edit_close:
 .if !LINE_EDIT
 .if FREEMEM
 call memory_button_force
 .elseif !MARKED_DEST
 mov dx,offset go_button
 call set_button
 .endif
 .if TINY_EDIT
 xor dx,dx
 call edit_visibility
 .else
 mov ax,9
 xor dx,dx
 call show_item
 mov ax,7
 mov dx,5
 call show_item
 mov ax,4
 mov dx,5
 call show_item
 .endif
 .endif
 jmp refresh
edit_save:
 .if ROUNDTRIP_EDIT
 cmp byte ptr [bp+S_mode],20
 jne edit_fail /* Never save any part of a large file. */
 .endif
 call require_restore
 .if TINY_EDIT
 mov dx,offset source
 mov ax,0x4300
 int 0x21
 jc edit_fail
 test cl,1
 jnz edit_fail
 .endif
 .if LINE_EDIT
 cmp byte ptr [line_bad],0
 jne edit_fail
 cmp word ptr [line_index],-1
 jne edit_fail
 mov di,offset buffer
 xor si,si
line_save_loop:
 push si
 mov bx,si
 mov al,0xa
 mov dx,offset input
 call list_message
 pop si
 cmp ax,126
 ja edit_fail
 /* Check full result before copying, leaving room for CRLF. */
 mov dx,di
 add dx,ax
 cmp dx,offset buffer+8190
 ja edit_fail
 push si
 mov si,offset input
 call copy_z
 pop si
 inc si
 cmp si,[line_count]
 je line_save_done
 cmp di,offset buffer+8188
 ja edit_fail
 mov word ptr [di],0x0a0d
 add di,2
 jmp line_save_loop
line_save_done:
 mov ax,di
 sub ax,offset buffer
 .else
 call get_editor
 cmp ax,8191
 jae edit_fail
 .endif
 mov [bp+S_edit_length],ax
 /* Copy pipeline creates a new temp, never clobbers existing files. */
 mov si,offset temp_name
 .if MENU_SERVICE || (DOS_MASK & 16)
 call copy_input_z
 .else
 mov di,offset input
 call copy_z
 .endif
 .if DOS_MASK & (1|8)
 mov si,-1
 .endif
 jmp copy_create
 .if ROUNDTRIP_EDIT
/* No open DOS handle between pages. Reopen and seek to the next byte.
   Modes 21 and 22 permanently disable Save until browsing resumes;
   mode 22 is the final page. Reserve two bytes and avoid splitting CRLF. */
preview_next:
 .if !MARKED_DEST
 cmp byte ptr [bp+S_mode],22
 je edit_close
 .endif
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
 .if WIN1_FIX == 6
 mov ax,[bp+S_preview_hwnd]
 mov dx,offset buffer
 jmp native_set_text
 .else
 mov si,9
 mov dx,offset buffer
 jmp set_text
 .endif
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
 .endif
 .if !LINE_EDIT
get_editor:
 mov dx,offset buffer
 .if ROUNDTRIP_EDIT
get_editor_into:
 .endif
 mov ax,9
 mov cx,8192
 jmp get_text
 .endif
edit_commit:
 /* A complete temp exists. Retain original as backup. */
 mov dx,offset source
 mov di,offset backup_name
 call rename_pair
 jc copy_remove
 mov dx,offset input
 mov di,offset source
 call rename_pair
 jc edit_rollback
 .if DUAL_PANE
 mov byte ptr [other_valid],0
 .endif
 jmp edit_close
edit_rollback:
 mov dx,offset backup_name
 mov di,offset source
 call rename_pair
 jmp copy_remove
 .endif

