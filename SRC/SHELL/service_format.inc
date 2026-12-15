/* Compact unsigned size, exact through 9999 bytes; truncated binary units
   thereafter, one fractional digit for 1..99 scaled units. */
compact_size:
 mov bx,0x6b62
size_test:
 or dx,dx
 jnz size_scale
 cmp ax,9999
 jbe size_integer
size_scale:
 mov bl,bh
 mov bh,'m'
 mov cx,10
size_shift_bit:
 shr dx,1
 rcr ax,1
 loop size_shift_bit
 jmp size_test
size_integer:
 push bx
 call decimal16
 pop ax
 stosb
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
