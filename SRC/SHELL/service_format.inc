/* AL=0..99 -> two fixed-width decimal digits (8086 AAM). */
 .if DETAILS_DATE || CLOCK || CAP_STATUS || (LEAN_UX & 16)
decimal2:
 aam
 xchg al,ah
 add ax,0x3030
 stosw
 ret
 .endif
 .if CLOCK || CAP_STATUS
/* Local DOS date/time snapshot; no timer, no disk access. */
clock_suffix:
 .if CAP_STATUS && !CLOCK
 mov ax,0x5b20 /* space + [ */
 .else
 mov ax,0x2020
 .endif
 stosw
 mov ah,0x2a
 push es
 push di
 int 0x21
 pop di
 pop es
 mov ax,dx
 mov bl,'/'
 call decimal_pair
 .if CAP_STATUS && !CLOCK
 mov ax,0x205d /* ] + space */
 stosw
 mov al,'['
 .else
 mov al,' '
 .endif
 stosb
 .if TIMER_SERVICE
 mov cx,[last_minute]
 .else
 mov ah,0x2c
 push es
 push di
 int 0x21
 pop di
 pop es
 .endif
 mov ax,cx
 xchg al,ah
 mov bl,':'
 call decimal_pair
 .if CAP_STATUS && !CLOCK
 mov ax,0x005d
 stosw
 .else
 xor ax,ax
 stosb
 .endif
 ret
/* AX holds first (AL) and second (AH) decimal values, BL separator. */
decimal_pair:
 push ax
 call decimal2
 mov al,bl
 stosb
 pop ax
 mov al,ah
 jmp decimal2
 .endif
/* Compact unsigned size, exact through 9999 bytes; truncated binary units
   thereafter, one fractional digit for 1..99 scaled units. */
compact_size:
 mov bl,'b'
 or dx,dx
 jnz size_k
 cmp ax,9999
 jbe size_integer
size_k:
 mov bl,'k'
 call size_shift
 or dx,dx
 jnz size_m
 cmp ax,9999
 jbe size_scaled
size_m:
 mov bl,'m'
 call size_shift
size_scaled:
size_integer:
 push bx
 call decimal16
 pop ax
 stosb
 ret
size_shift:
 mov cx,10
size_shift_bit:
 shr dx,1
 rcr ax,1
 loop size_shift_bit
 ret
/* Every displayed integer is 16-bit: file count, DOS year, or scaled size.
   The compact-size service performs the 32-bit scaling first. */
decimal16:
 xor cx,cx
 mov bx,10
digit_loop:
 xor dx,dx
 div bx
 push dx
 inc cx
 or ax,ax
 jnz digit_loop
digit_emit:
 pop ax
 add al,'0'
 stosb
 loop digit_emit
 ret
