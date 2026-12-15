.intel_syntax noprefix
.code16
.arch i8086
.text
.global start
.include "sizes.inc"
.if (DATA_SIZE & 1) || DATA_SIZE > 510
.error "initialised data must be even and <=510 bytes"
.endif
.set scratch,16
.set prob,0x1000
.set probcount,338
start:
 pushf
 push ax
 push bx
 push cx
 push dx
 push si
 push di
 push bp
 push ds
 push es
 /* Real-mode test: reject a DPMI client before modifying CS. */
 mov ax,0x1686
 int 0x2f
 xchg ax,cx /* CX is replaced before initialising probabilities. */
 jcxz alias_failed
 cld
 push ss
 pop es
 mov di,prob
 mov al,128
 mov cx,probcount
 rep stosb
 push cs
 pop es
 push cs
 pop ds
 mov si,offset tramp
 mov di,OUTPUT_SIZE
 push di
 /* CX is zero after the probability-table REP STOSB. */
 mov cl,tramp_end-tramp
 rep movsb
 push ss
 pop ds
 ret
alias_failed:
 mov ax,0x4c01
 int 0x21
tramp:
 mov si,scratch
 lodsw
 xchg ax,dx
 mov bp,scratch+slots-stream
 xor di,di
next_token:
 mov bx,prob+256
 call getbit
 jnc literal
 inc bx
 call getbit
 jc relocate
 /* number advances BX to the first context itself. */
 call number
 inc ax
 push ax
 mov bl,297-256 /* BH remains the 0x11 context page. */
 call number
 pop cx
 push si
 mov si,di
 sub si,ax
 /* A single segment override per instruction avoids the interrupted
    REP + segment-override restart issue on original 8086/8088 CPUs. */
match_copy:
 es movsb
 loop match_copy
 pop si
 jmp done_token
literal:
 /* Probabilities occupy a page-aligned table. BL is the literal tree;
    its eighth shift sets CF while leaving BH at the probability page. */
 mov bx,prob+1
litloop:
 call getbit
 adc bl,bl
 jnc litloop
 xchg ax,bx /* Literal in BL; BX is reset before the next token. */
 stosb
 jmp done_token
relocate:
 xchg si,bp
 movsw
 movsw
 xchg si,bp
done_token:
 cmp di,OUTPUT_SIZE
 jb next_token
 push es
 pop ds
 mov si,FILTER_START
filter_loop:
 lodsb
 and al,0xfe
 cmp al,0xe8
 jne filter_next
 lodsw
 sub ax,si
 mov [si-2],ax
filter_next:
 cmp si,CODE_SIZE-2
 jb filter_loop
 push ss
 pop es
 mov di,scratch
 push di
 xor ax,ax
 mov cx,prob+probcount-scratch
 rep stosb
 mov si,CODE_SIZE
 pop di
 mov cl,DATA_SIZE/2
 rep movsw
 pop es
 pop ds
 pop bp
 pop di
 pop si
 pop dx
 pop cx
 pop bx
 pop ax
 popf
 .byte 0xe9
 .word -(OUTPUT_SIZE+(. - tramp)+2)
number:
 mov ax,1
numloop:
 inc bx
 call getbit
 jnc numdone
 inc bx
 call getbit
 adc ax,ax
 jmp numloop
numdone:
 ret
getbit:
 /* CX is decoder scratch: all callers either ignore it or reload the
    match length from the stack. CH enters zero (REP or previous getbit)
    and is zero on return; entry CX is
    restored by the outer bootstrap. */
 push ax
 mov cl,4
 mov al,[bx]
 mov ah,al
 cmp dl,al
 jae one
 neg ah
 shr ah,cl
 add [bx],ah
 jmp calc
one:
 inc ch
 sub dl,al
 shr ah,cl
 sub [bx],ah
 neg al
calc:
 mul dh
 xor dh,dh
 add ax,dx
 xchg ax,dx
 or dh,dh
 jnz normdone
 lodsb
 mov dh,dl
 mov dl,al
normdone:
 shr ch,1
 pop ax
 ret
tramp_end:
stream: .incbin "stream.bin"
slots: .incbin "slots.bin"
stream_end:
