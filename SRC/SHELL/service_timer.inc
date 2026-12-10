 .if TIMER_SERVICE
/* One window timer, no callback thunk. The tick consumer is only called
   from the outer message loop. No extra code for Full-only clients. */
timer_start:
 push word ptr [main]
 p 1
 p 10000
 zero
 push ax
 api 2,10 /* SetTimer(HWND, id, milliseconds, NULL) */
 ret
timer_tick:
 .if FREEMEM
 call sample_memory
 je timer_clock
 call memory_button
timer_clock:
 .endif
 mov ah,0x2c
 int 0x21
 cmp cx,[last_minute]
 je timer_done
 jmp caption_sampled
timer_done:
 ret
 .if FREEMEM
/* GlobalCompact(0): largest contiguous block, not total free heap.
   ZF set if unchanged; sample only from outer pump or explicit command. */
sample_memory:
 zero
 push ax
 api 1,25
 cmp dx,[mem_free+2]
 jne memory_changed
 cmp ax,[mem_free]
memory_changed:
 mov [mem_free],ax
 mov [mem_free+2],dx
 ret
 .endif
 .endif
 .if CAP_STATUS
/* Shared caption buffer; no access to file scratch. */
 .if TIMER_SERVICE && FREEMEM
sample_caption:
 call sample_memory
 call memory_button
 .endif
idle_caption:
 .if TIMER_SERVICE
 mov ah,0x2c
 int 0x21
caption_sampled:
 mov [last_minute],cx
 .endif
 cld
 push es
 push ds
 pop es
 mov si,offset caption
 mov di,offset capbuf
 call copy_z
 call clock_suffix
 pop es
 mov dx,offset capbuf
set_caption:
 push word ptr [main]
 push ds
 push dx
 api 2,37
 ret
 .endif

 .if FREEMEM
/* Browser button shares caption buffer, size formatter and WM_SETTEXT.
   Do not overwrite Save/Next/Exit while the native editor is active. */
memory_button:
 .if COMPACT_EDIT
 cmp byte ptr [mode],20
 jae memory_button_done
 .endif
memory_button_force:
 cld
 push es
 push ds
 pop es
 mov di,offset capbuf
 mov ax,0x5226 /* &R */
 stosw
 mov ax,0x6e75 /* un */
 stosw
 mov ax,0x5b20 /* space + [ */
 stosw
 mov ax,[mem_free]
 mov dx,[mem_free+2]
 call compact_size
 mov ax,0x005d
 stosw
 pop es
 mov dx,offset capbuf
 jmp set_button
memory_button_done:
 ret
 .endif
