/* Shared browser action prologue. */
reset_restore:
 call reset_mode
/* Restore task directory before every operation. Path cached after list read. */
restore:
 mov al,[bp+S_path]
 or al,al
 jz restore_ok
 sub al,'A'
 mov dl,al
 mov ah,0x0e
 int 0x21
 mov ah,0x19
 int 0x21
 cmp al,dl
 jne restore_bad
 mov dx,offset path
 mov ah,0x3b
 int 0x21
 ret
restore_bad:
 stc
restore_ok:
 /* Empty path arrives with CF clear; restore_bad arrives with CF set. */
 ret
refresh:
 call require_reset_restore
 mov si,offset spec
 jmp pattern
open_item:
 call require_reset_restore
 call selected
 jc open_done
 jnz navigate
 /* Built-in exact TXT/LOG/CFG/INI associations; DOS 8.3 only.
    selected() leaves SI immediately after the stripped filename NUL. */
 mov dx,offset source
 call extension_kind
 jc lean_no_match
 mov bx,offset lean_extensions
 mov cl,4
lean_match_loop:
 cmp ax,word ptr cs:[bx]
 jne lean_match_next
 cmp ch,byte ptr cs:[bx+2]
 je lean_edit_match
lean_match_next:
 add bx,3
 dec cl
 jnz lean_match_loop
lean_no_match:
 mov si,offset source
 call exec_legacy
 jc fail_dir
open_done:
 ret /* callback success continuation */
lean_edit_match:
 jmp edit_load_selected
lean_extensions:
 .ascii "txtlogcfgini"
fail_dir:
 jmp failed
parent_dir:
 call require_reset_restore
 cmp byte ptr [bp+S_path+3],0
 je open_done
 mov si,offset parent_path
 jmp navigate_spec
navigate:
 mov si,offset source
navigate_spec:
 mov di,offset spec
copy_spec:
 call copy_z
 mov si,di
pattern:
 /* Suppress the entire DlgDirList + DOS detail refresh, not just ADDSTRING. */
 xor dx,dx
 call list_visibility
 call pattern_scan
 pushf
 mov dx,5
 call list_visibility
 popf
 jc fail_dir
 call focus_list
 mov dx,offset path
 call set_header
 call show_stats
list_ready:
 mov byte ptr [bp+S_valid_list],1
 ret /* callback success continuation */
pattern_scan:
 xor ax,ax
 mov [bp+S_tag_count],ax
 mov [bp+S_batch_index],ax
 mov [bp+S_batch_left],ax
 mov [bp+S_valid_list],al
 mov word ptr [si],0x2e2a
 mov word ptr [si+2],0x002a
 push word ptr [bp+S_main]
 ptr spec
 p 7
 inc ax
 push ax
 mov ax,0xc010 /* directories/drives only; common DOS file enumeration */
 push ax
 api 2,100,1
 or ax,ax
 jz pattern_error
 /* DOS AH=47 returns directory without drive or leading slash. */
 mov ah,0x19
 int 0x21
 add al,'A'
 mov [bp+S_path],al
 mov word ptr [bp+S_path+1],0x5c3a
 xor dx,dx
 mov si,offset path+3
 mov ah,0x47
 int 0x21
 jc pattern_error
 jmp detail_scan
pattern_error:
 stc
 ret
/* Native selection for both names and decorated file rows.
   Preclear source so an absent selection is rejected. Strip the displayed
   size before any file operation; directory paths are left native. */
selected:
 call read_selected_row
 jc pattern_error
 cmp byte ptr [bp+S_row],'['
 jne row_to_source
 mov byte ptr [source],0
 push word ptr [bp+S_main]
 ptr source
 p 7
 api 2,99,1 /* DlgDirSelect */
 cmp byte ptr [source],1
 jb pattern_error
 or ax,ax
 jz pattern_error
 ret
row_to_source:
 mov si,offset row+1
 mov di,offset source
row_copy_name:
 lodsb
 cmp al,32
 jne row_copy_byte
 xor al,al
row_copy_byte:
 mov [di],al
 inc di
 or al,al
 jnz row_copy_name
 mov si,di
 cbw /* AL=0, preserve ZF from OR AL,AL */
 ret
/* File rows start with a blank or ASCII cross byte (2Bh). Directory
   rows stay native for DlgDirSelect. */
current_row:
 mov al,0x9
 call list_message
 xchg ax,bx
 ret
 /* Shared selected row fetch. SI survives USER calls. CF on failure. */
read_selected_row:
 cmp byte ptr [bp+S_valid_list],1
 jne pattern_error
 call current_row
 js pattern_error
 mov si,bx
 call row_text
 jle pattern_error
 ret
/* SI holds chosen index across USER calls. */
select_row:
 mov al,0x7
 jmp list_message
row_text:
 mov al,0xa
row_message:
 mov dx,offset row
/* Details uses the SAME native listbox and dedicated row scratch.
   Only one DOS file search per directory. No DOS OPEN per file.
   DTA is restored before each Windows API call, even on search errors. */
list_message:
 /* AL is the low byte of the Win16 LB_* message. */
 mov ah,4
list_control:
 mov cx,7
/* CX=control, AX=message, BX=wParam, DS:DX=lParam. Reuse the same
   native message gateway for listboxes and text controls. */
item_message:
 push word ptr [bp+S_main]
 push cx
 push ax
 push bx
 push ds
 push dx
item_message_call:
 api 2,101,1 /* SendDlgItemMessage */
 or ax,ax
 ret
/* One shared list visibility path. */
list_visibility:
 mov ax,[bp+S_native_handles+8]
 jmp show_window
detail_scan:
 xor ax,ax
 mov [bp+S_file_count],ax
 mov [bp+S_total],ax
 mov [bp+S_total+2],ax
 push es
 mov ah,0x2f
 int 0x21
 mov [bp+S_old_dta],bx
 mov [bp+S_old_dta+2],es
 pop es
 call set_dta
 mov dx,offset filter_pattern
 xor cx,cx /* Normal, archive and read-only files; no dirs/hidden/system. */
 mov ah,0x4e
 jmp search_entry
next_detail:
 call set_dta
 mov ah,0x4f
search_entry:
 int 0x21
 push ax
 pushf
 call restore_dta
 popf
 pop ax
 jc search_end
 /* Format FILENAME  <decimal bytes>  YYYY-MM-DD [R]. No GDI or CRT. */
 push es
 push ds
 pop es
 mov si,offset dta+30
 mov di,offset row
 mov al,32
 stosb
 call copy_z
 mov ax,[dta+26]
 mov dx,[dta+28]
 inc word ptr [bp+S_file_count]
 add [bp+S_total],ax
 adc [bp+S_total+2],dx
 test byte ptr [bp+S_details],8
 jz finish_row
 mov cx,offset row+15
 sub cx,di
 push ax
 mov al,' '
 rep stosb
 pop ax
 call compact_size
finish_row:
 xor ax,ax
 stosb
 pop es
 mov al,0x1 /* LB_ADDSTRING */
 xor bx,bx
 call row_message
 js detail_error
 jmp next_detail
search_end:
 cmp ax,18 /* no more files */
 je detail_done
 cmp ax,2 /* DOS 2: no matching files */
 je detail_done
detail_error:
 stc
detail_done:
 ret
/* Detail mode only: single pass totals and one DOS free-space query.
   Reuse the text setter, row buffer and decimal formatter.
   DOS 2 FAT volumes fit in 32 bits. On larger volumes the sum saturates. */
show_stats:
 push es
 push ds
 pop es
 mov di,offset row
 mov ax,[bp+S_total]
 mov dx,[bp+S_total+2]
 call compact_size
 mov si,offset stats_slash
 call copy_z
 mov ax,[bp+S_tag_count]
 mov si,offset tagged_text
 or ax,ax
 jnz stats_count
 mov ax,[bp+S_file_count]
 mov si,offset files_text
stats_count:
 call decimal16
 call copy_z
 /* AH=36: AX sectors/cluster, BX free clusters, CX bytes/sector. */
 xor dx,dx
 mov ah,0x36
 int 0x21
 inc ax /* DOS AH=36 invalid-drive sentinel FFFFh */
 jz unknown_free
 dec ax
 /* DOS 2/3 FAT: bytes per cluster normally fit in a word.
    For unusual >=64K clusters, show unknown rather than wrap. */
 mul cx
 or dx,dx
 jnz unknown_free
 mul bx
 call compact_size
 jmp free_suffix
unknown_free:
 mov al,'?'
 stosb
free_suffix:
 mov si,offset free_text
 call copy_z
 /* Commit footer before reusing the row buffer for caption.
    Keep the caller ES saved across both synchronous text updates. */
 mov dx,offset row
 mov ax,[bp+S_native_handles+6]
 call native_set_text
stats_caption:
 /* Refresh the clock and memory together; DOS supplies HH:MM on XT,
    no RTC, timer, extra control or USER import required. */
 push ds
 pop es
 mov di,offset row
 mov si,offset caption
 call copy_z
 mov ax,0x5b20
 stosw
 mov ah,0x2c
 int 0x21
 mov al,ch
 aam
 xchg al,ah
 add ax,0x3030
 stosw
 mov al,':'
 stosb
 mov al,cl
 aam
 xchg al,ah
 add ax,0x3030
 stosw
 mov al,124
 stosb
 push es
 zero
 push ax
 api 1,25,1 /* GlobalCompact(0); Win16 preserves DI */
 pop es
 call compact_size
 mov ax,93
 stosw
 pop es
 mov ax,[bp+S_main]
 mov dx,offset row
native_set_text:
 push ax
 push ds
 push dx
 api 2,37,1 /* SetWindowText */
 ret
tag_toggle:
 cmp byte ptr [bp+S_mode],20
 jae tag_ret
 call read_selected_row
 jc tag_ret
 cmp byte ptr [bp+S_row],'['
 je tag_ret
 mov di,1
 xor byte ptr [bp+S_row],0x0b /* space (20h) <-> cross (2Bh) */
 jp tag_replace
 neg di
tag_replace:
 /* Suppress only the transient insertion. Native deletion and
    selection repaint normally. Insert first to preserve allocation safety. */
 xor bx,bx
 call tag_redraw
 mov bx,si
 mov al,0x2
 call row_message
 push ax
 mov bx,1
 call tag_redraw
 pop ax
 cmp ax,si
 jne tag_refresh
 lea bx,[si+1]
 mov al,0x3
 call list_message
 js tag_refresh
 add [bp+S_tag_count],di
 mov bx,si
 call select_row
 jmp show_stats
tag_ret:
 ret
tag_refresh:
 jmp refresh
tag_redraw:
 mov ax,0x0b
 jmp list_control
/* Rank by file/dir group, then native index. Circular unsigned distance
   guarantees files precede directories even if the native sort differs. */
letter_cycle:
 cmp byte ptr [bp+S_valid_list],1
 jne tag_ret
 mov [bp+S_letter_key],al
 call current_row
 mov si,bx
 mov di,-1
 call letter_rank
 jc letter_start
 jnz letter_start
 xchg ax,di
letter_start:
 mov [bp+S_letter_origin],di
 or di,-1
 xor si,si
letter_next:
 call letter_rank
 jc letter_end
 jnz letter_skip
 sub ax,[bp+S_letter_origin]
 dec ax
 cmp ax,di
 jae letter_skip
 mov di,ax
letter_skip:
 inc si
 jmp letter_next
letter_end:
 cmp di,-1
 je tag_ret
 mov bx,di
 add bx,[bp+S_letter_origin]
 inc bx
 and bh,0x7f
 jmp select_row
/* CF=end/error; ZF=matches letter; AX=logical rank. */
letter_rank:
 or si,si
 js tags_done
 mov bx,si
 call row_text
 js tags_done
 mov ax,[bp+S_row]
 mov dx,si
 cmp al,'['
 jne letter_compare
 or dh,0x80
letter_compare:
 mov al,ah
 or al,0x20
 cmp al,[bp+S_letter_key]
 mov ax,dx
 clc
 ret
/* Iterator shared by Copy/Delete. Only explicit tagged DOS file rows. */
batch_begin:
 xor ax,ax
 mov [bp+S_batch_index],ax
 mov ax,[bp+S_tag_count]
 mov [bp+S_batch_left],ax
 ret
next_tag:
 cmp byte ptr [bp+S_valid_list],1
 jne tags_done
 mov bx,[bp+S_batch_index]
 inc word ptr [bp+S_batch_index]
 call row_text
 js tags_done
 jz next_tag
 cmp byte ptr [bp+S_row],0x2b
 jne next_tag
 dec word ptr [bp+S_batch_left]
 jmp row_to_source
tags_done:
 stc
 ret

