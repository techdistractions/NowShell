.intel_syntax noprefix
.code16
.arch i8086
.text
.global start
.include "sizes.inc"
.set scratch,16
.set prob,0x1000
.set probcount,5*256+82
.set lastdist,prob-2
.set tok,prob+5*256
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
 mov ax,0x1686
 int 0x2f
 xchg ax,cx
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
 mov cx,tramp_end-tramp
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
 mov bp,scratch+STREAM_SIZE
 xor di,di
next_token:
 mov bx,prob
 cmp di,0x9a
 jb token
 mov ax,word ptr es:[di-2]
 call classify
 jz group1
 mov al,ah
 call classify
 jz group2
 cmp ah,0xeb
 je group4
 and ah,0xf0
 cmp ah,0x80
 je group3
 cmp ah,0x70
 jne token
group4:
 inc bh
group3:
 inc bh
group2:
 inc bh
group1:
 inc bh
token:
 call getbit
 jnc literal
 mov bx,tok+1
 call getbit
 jc relocate
 call number
 inc ax
 push ax
 mov bl,41
 call number
 dec ax
 jnz newdist
 mov ax,[lastdist]
newdist:
 mov [lastdist],ax
 pop cx
 push si
 mov si,di
 sub si,ax
match_copy:
 es movsb
 loop match_copy
 pop si
 jmp done_token
literal:
 inc bx
litloop:
 call getbit
 adc bl,bl
 jnc litloop
 xchg ax,bx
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
 mov si,0x98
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
classify:
 and al,0xfe
 cmp al,0xe8
 je classified
 and al,0xf8
 cmp al,0xb8
classified:
 ret
number:
 mov ax,1
numloop:
 call nextbit
 jnc classified
 call nextbit
 adc ax,ax
 jmp numloop
nextbit:
 inc bx
getbit:
 push ax
 mov cl,4
 mov al,[bx]
 mov ah,al
 cmp dl,al
 pushf
 jae one
 neg ah
 shr ah,cl
 add [bx],ah
 jmp calc
one:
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
 popf
 cmc
 pop ax
 ret
tramp_end:
