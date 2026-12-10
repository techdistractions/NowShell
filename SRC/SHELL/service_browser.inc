/* Shared browser action prologue. */
reset_restore:
 call reset_mode
/* Restore task directory before every operation. Path cached after list read. */
restore:
 mov al,[path]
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
 .if DUAL_PANE
 cmp byte ptr [startup_split],2
 jne refresh_active
 cmp byte ptr [other_valid],0
 jne refresh_active
 mov byte ptr [startup_split],0
refresh_active:
 .endif
 mark 16
 call reset_restore
 jc fail_dir
 mov si,offset spec
 jmp pattern
open_item:
 call reset_restore
 jc fail_dir
 call selected
 jc open_done
 or ax,ax
 jnz navigate
 .if EDIT_PATTERNS
 call edit_match
 jc edit_load_selected
 .elseif LEAN_UX & 2
 /* Built-in exact TXT/LOG/CFG/INI associations; DOS 8.3 only.
    selected() leaves SI immediately after the stripped filename NUL. */
 cmp si,offset source+6
 jb lean_no_match
 cmp byte ptr [si-5],'.'
 jne lean_no_match
 mov ax,[si-4]
 or ax,0x2020
 mov dl,[si-2]
 or dl,0x20
 mov bx,offset lean_extensions
 mov cx,4
lean_match_loop:
 cmp ax,word ptr cs:[bx]
 jne lean_match_next
 cmp dl,byte ptr cs:[bx+2]
 je edit_load_selected
lean_match_next:
 add bx,3
 loop lean_match_loop
lean_no_match:
 .endif
 mov si,offset source
 call exec_legacy
 jc fail_dir
open_done:
 ret /* callback success continuation */
 .if LEAN_UX & 2
lean_extensions:
 .ascii "txtlogcfgini"
 .endif
fail_dir:
 jmp failed
navigate:
 mov si,offset source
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
 call show_stats
list_ready:
 .if SWITCH_COLUMNS
 call split_columns
 .endif
 .if CAP_STATUS
 call idle_caption
 .endif
 mark 18
 mov byte ptr [valid_list],1
 .if DUAL_PANE
 /* First refresh populates both panes from same directory, no drive probe. */
 cmp byte ptr [startup_split],2
 je split_ready
 inc byte ptr [startup_split]
 call pane_swap
 cmp byte ptr [startup_split],1
 je refresh
 call restore
split_ready:
 .endif
 ret /* callback success continuation */
pattern_scan:
 .if CAP_STATUS
 push si
 mov dx,offset reading_title
 call set_caption
 pop si
 .endif
 mov byte ptr [valid_list],0
 .if SWITCH_COLUMNS
 push si
 call refresh_columns
 pop si
 .endif
 mov word ptr [si],0x2e2a
 mov word ptr [si+2],0x002a
 push word ptr [main]
 ptr spec
 .if SWITCH_COLUMNS
 push word ptr [active_list]
 p 8
 .elseif DUAL_PANE
 mov ax,[active_list]
 push ax
 inc ax
 push ax
 .else
 p 7
 inc ax
 push ax
 .endif
 mov ax,0xc010 /* directories/drives only; common DOS file enumeration */
 push ax
 api 2,100
 mark 17
 or ax,ax
 jz pattern_error
 /* DOS AH=47 returns directory without drive or leading slash. */
 mov ah,0x19
 int 0x21
 add al,'A'
 mov [path],al
 mov word ptr [path+1],0x5c3a
 xor dx,dx
 mov si,offset path+3
 mov ah,0x47
 int 0x21
 jc pattern_error
 jmp detail_scan
pattern_error:
 stc
 ret
/* DlgDirSelect: AX nonzero directory/drive; CF set for no selection. */
selected:
 cmp byte ptr [valid_list],1
 jne selected_empty
 /* Read exact row text; never pass a decorated filename to DOS. */
 mov ax,0x409 /* LB_GETCURSEL */
 xor bx,bx
 xor dx,dx
 call list_message
 or ax,ax
 js selected_empty
 xchg ax,bx
 mov ax,0x40a /* LB_GETTEXT */
 mov dx,offset source
 call list_message
 or ax,ax
 js selected_empty
 cmp byte ptr [source],'['
 je native_select
 mov si,offset source
strip_details:
 lodsb
 or al,al
 jz detail_selected
 cmp al,' '
 .if ALIGN_COLUMNS == 2
 je strip_end
 cmp al,9
 .endif
 jne strip_details
strip_end:
 mov byte ptr [si-1],0
detail_selected:
 xor ax,ax
 cmp byte ptr [source],1 /* CF iff empty */
 ret
native_select:
 mov byte ptr [source],0
 push word ptr [main]
 ptr source
 .if DUAL_PANE || SWITCH_COLUMNS
 push word ptr [active_list]
 .else
 p 7
 .endif
 api 2,99
 cmp byte ptr [source],1 /* CF iff empty, preserve AX */
 ret
selected_empty:
 stc
 ret
/* Details uses the SAME native listbox and copy scratch buffer.
   Only one DOS file search per directory. No DOS OPEN per file.
   DTA is restored before each Windows API call, even on search errors. */
list_message:
 .if DUAL_PANE || SWITCH_COLUMNS
 mov cx,[active_list]
 .else
 mov cx,7
 .endif
/* CX=control, AX=message, BX=wParam, DS:DX=lParam. Reuse the same
   native message gateway for listboxes and text controls. */
item_message:
 push word ptr [main]
 push cx
 push ax
 push bx
 push ds
 push dx
 api 2,101 /* SendDlgItemMessage */
 ret
/* One shared list visibility path. */
list_visibility:
 .if WIN1_FIX == 6
 mov ax,[native_handles+14]
 jmp show_window
 .else
 mov ax,7
 jmp show_item
 .endif
detail_scan:
 .if STATS
 xor ax,ax
 mov [file_count],ax
 mov [total],ax
 mov [total+2],ax
 .endif
 push es
 mov ah,0x2f
 int 0x21
 mov [old_dta],bx
 mov [old_dta+2],es
 pop es
 call set_dta
 .if MENU_SERVICE
 mov dx,[active_filter]
 or dx,dx
 jnz scan_pattern
 mov dx,offset wildcard
scan_pattern:
 .else
 mov dx,offset filter_pattern
 .if DUAL_PANE
 cmp byte ptr [filter],0
 je scan_pattern
 mov dx,offset filter
scan_pattern:
 .endif
 .endif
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
 call copy_z
 mov ax,[dta+26]
 mov dx,[dta+28]
 .if STATS
 inc word ptr [file_count]
 add [total],ax
 adc [total+2],dx
 .if WIN1_FIX != 6
 jnc total_ok
 or word ptr [total],-1
 or word ptr [total+2],-1
total_ok:
 .endif
 .endif
 .if WIN1_FIX == 6 && LEAN_UX == 63
 test byte ptr [details],8
 .else
 test byte ptr [details],1
 .endif
 jz finish_row
 .if ALIGN_COLUMNS == 1
 mov cx,offset row+14
 sub cx,di
 push ax
 mov al,' '
 rep stosb
 pop ax
 .elseif ALIGN_COLUMNS == 2
 push ax
 mov al,9
 stosb
 pop ax
 .else
 push ax
 mov ax,0x2020
 stosw
 pop ax
 .endif
 call compact_size
 .if DETAILS_DATE
 mov ax,0x2020
 stosw
 mov ax,[dta+24]
 or ax,ax
 jz no_date
 mov cl,9
 shr ax,cl
 add ax,1980
 call decimal16
 mov al,'-'
 stosb
 mov ax,[dta+24]
 mov cl,5
 shr ax,cl
 and al,15
 call decimal2
 mov al,'-'
 stosb
 mov al,[dta+24]
 and al,31
 call decimal2
no_date:
 .endif
 .if DETAILS_RO
 test byte ptr [dta+21],1 /* read-only */
 jz no_attr
 mov ax,0x5220 /* space + R */
 stosw
no_attr:
 .endif
finish_row:
 xor ax,ax
 stosb
 pop es
 mov ax,0x401 /* LB_ADDSTRING */
 xor bx,bx
 mov dx,offset row
 call list_message
 or ax,ax
 js detail_error
 jmp next_detail
search_end:
 cmp ax,18 /* no more files */
 je detail_done
 cmp ax,2 /* no matching files */
 jne detail_error
detail_error:
 stc
detail_done:
 ret
 .if STATS
/* Detail mode only: single pass totals and one DOS free-space query.
   Reuse the text setter, row buffer and decimal formatter.
   DOS 2 FAT volumes fit in 32 bits. On larger volumes the sum saturates. */
show_stats:
 push es
 .if LEAN_UX & 1
 mov dx,offset path
 call set_header
 push ds
 pop es
 mov di,offset row
 .else
 push ds
 pop es
 mov si,offset path
 mov di,offset row
 call copy_z
 .if MENU_SERVICE
 mov si,[active_filter]
 or si,si
 jz no_active_filter
 mov al,' '
 stosb
 call copy_z
no_active_filter:
 .elseif DUAL_PANE
 cmp byte ptr [filter],0
 je header_no_filter
 mov al,' '
 stosb
 mov si,offset filter
 call copy_z
header_no_filter:
 .endif
 .if ROUNDTRIP_EDIT
 /* Header is path/filter only. WM_SETTEXT consumes the scratch text
    synchronously; reinitialize string registers before making the footer. */
 mov dx,offset row
 call set_header
 push ds
 pop es
 mov di,offset row
 .else
 mov ax,0x2020
 stosw
 .endif
 .endif /* lean direct path header */
 mov ax,[total]
 mov dx,[total+2]
 call compact_size
 mov si,offset stats_slash
 call copy_z
 mov ax,[file_count]
 call decimal16
 mov si,offset files_text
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
 .if MENU_SERVICE
stats_finish:
 .endif
 .if LEAN_UX & 16
 .if LEAN_UX & 32
 /* Commit footer before reusing the row buffer for caption.
    Keep the caller ES saved across both synchronous text updates. */
 mov dx,offset row
 .if WIN1_FIX == 6
 mov ax,[native_handles+12]
 call native_set_text
 .else
 mov si,6
 call set_text
 .endif
 push ds
 pop es
 mov di,offset row
 mov si,offset caption
 call copy_z
 .endif
 /* Suffix of native footer: no extra window, data or USER import. */
 mov al,' '
 stosb
 mov ah,0x2c
 int 0x21
 mov al,ch
 call decimal2
 mov al,':'
 stosb
 mov al,cl
 call decimal2
 mov ax,0x5b20 /* space [ */
 stosw
 .if !(LEAN_UX & 32)
 push di
 .endif
 push es
 zero
 push ax
 api 1,25 /* GlobalCompact(0); Win16 preserves DI */
 pop es
 .if !(LEAN_UX & 32)
 pop di
 .endif
 call compact_size
 mov ax,0x005d /* ] and NUL */
 stosw
 .endif
 .if CLOCK
 call clock_suffix
 .endif
 pop es
 .if LEAN_UX & 32
 .if WIN1_FIX >= 5
 mov ax,[main]
 mov dx,offset row
native_set_text:
 push ax
 push ds
 push dx
 .else
 push word ptr [main]
 ptr row
 .endif
 api 2,37 /* SetWindowText */
 ret
 .else
 mov dx,offset row
 .if ROUNDTRIP_EDIT
 .if DUAL_PANE
 mov si,[active_list]
 dec si /* list IDs 7/30 -> footer IDs 6/29 */
 .else
 mov si,6
 .endif
 jmp set_text
 .else
 jmp set_header
 .endif
 .endif
 .endif
