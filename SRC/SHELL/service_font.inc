/* Optional Win3 font, before the first browser population. Use zeroed editor
   scratch for LOGFONT16 (18-byte prefix, 32-byte face). Earlier versions
   retain their original control font. The font is released on normal shell exit. */
font_init:
 cmp byte ptr [bp+S_font_version],3
 jb font_done
 mov ax,offset font_section
 mov bx,ds
 mov dx,offset font_key
 mov si,offset roundtrip_buf+18
 mov cx,32
 call lean_profile_args
 xchg ax,cx
 jcxz font_done
 call resolve_gdi
 jc font_done
 mov bx,offset roundtrip_buf
 mov byte ptr [bx],10
 push ds
 push bx
 api 3,57,1 /* CreateFontIndirect */
 or ax,ax
 jz font_done
 mov [bp+S_font_handle],ax
 xchg ax,di
 mov si,8
font_apply:
 mov bx,di
 mov ax,0x30 /* WM_SETFONT */
 mov cx,si
 xor dx,dx
 call item_message
 dec si
 cmp si,6
 jae font_apply
font_done:
 ret
