/* Optional startup preferences. The numbered menu reader is the only
   GetProfileString call site. No disk I/O in click/paint handlers. */
preferences_init:
 .if EDIT_PATTERNS
 mov ax,offset preferences_section
 mov dx,offset patterns_key
 mov bx,offset default_patterns
 mov si,offset edit_patterns
 call profile_read
 cmp ax,127
 jb patterns_ready
 mov byte ptr [edit_patterns],0 /* reject truncated lists */
patterns_ready:
 .endif
 .if APPEARANCE
 mov ax,offset preferences_section
 mov dx,offset colors_key
 mov bx,offset empty
 mov si,offset input
 call profile_read
 cmp ax,2
 jne preferences_done
 lodsb
 call palette_rgb
 jc preferences_done
 mov [area_fg],ax
 mov [area_fg+2],dx
 lodsb
 call palette_rgb
 jc preferences_done
 mov [area_bg],ax
 mov [area_bg+2],dx
 push dx
 push ax
 api 3,66 /* CreateSolidBrush(COLORREF) */
 mov [area_brush],ax
preferences_done:
 .endif
 ret
 .if EDIT_PATTERNS
/* Match exact suffix against semicolon-delimited *.EXT patterns.
   Case-insensitive ASCII, no file I/O. CF=1 if match. */
edit_match:
 mov si,offset source
find_dot:
 lodsb
 or al,al
 jz no_edit_match
 cmp al,'.'
 jne find_dot
 mov di,si
 mov bx,offset edit_patterns
pattern_start:
 cmp word ptr [bx],0x2e2a /* *. */
 jne next_pattern
 add bx,2
 mov si,di
pattern_compare:
 lodsb
 mov ah,[bx]
 or al,al
 jz extension_end
 or ax,0x2020
 cmp al,ah
 jne next_pattern
 inc bx
 jmp pattern_compare
extension_end:
 or ah,ah
 jz edit_match_yes
 cmp ah,';'
 je edit_match_yes
next_pattern:
 mov al,[bx]
 inc bx
 or al,al
 jz no_edit_match
 cmp al,';'
 jne next_pattern
 jmp pattern_start
edit_match_yes:
 stc
 ret
no_edit_match:
 clc
 ret
 .endif
 .if APPEARANCE
/* Eight native RGB colors; compact DOS bit order (blue, green, red).
   AL='0'..'7', DX:AX=COLORREF, CF=invalid. SI preserved. */
palette_rgb:
 sub al,'0'
 cmp al,7
 ja palette_bad
 mov bl,al
 xor dx,dx
 shr bl,1
 sbb dl,dl
 shr bl,1
 sbb ah,ah
 shr bl,1
 sbb al,al
 clc
 ret
palette_bad:
 stc
 ret
/* Win16 WM_CTLCOLOR: wParam=HDC, LOWORD(lParam)=HWND,
   HIWORD(lParam)=CTLCOLOR_*. Only browser lists and main EDIT area. */
area_color:
 cmp word ptr [area_brush],0
 je color_default
 mov ax,[bp+8]
 cmp ax,2 /* CTLCOLOR_LISTBOX */
 je paint_area
 cmp ax,1 /* CTLCOLOR_EDIT */
 jne color_default
 mov ax,[bp+6]
 cmp ax,[edit_hwnd] /* leave command bar native */
 je color_default
paint_area:
 push word ptr [bp+10]
 push word ptr [area_fg+2]
 push word ptr [area_fg]
 api 3,9 /* SetTextColor */
 push word ptr [bp+10]
 push word ptr [area_bg+2]
 push word ptr [area_bg]
 api 3,1 /* SetBkColor */
 mov ax,[area_brush]
 jmp done
color_default:
 jmp false
 .endif
