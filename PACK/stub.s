.intel_syntax noprefix
.code16
.arch i8086
.text
.global start
.include "sizes.inc"
.if DATA_SIZE > 255
.error "initialised data too large for byte-count restore"
.endif
.set scratch,0x2000
.set prob,0x3000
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
 cld
 push cs
 pop ds
 push ss
 pop es
 mov si,offset stream
 mov di,scratch
 mov cx,stream_end-stream
 rep movsb
 mov di,prob
 mov al,128
 mov cx,probcount
 rep stosb
 mov ax,0x1686
 int 0x2f
 push cs
 pop bx
 or ax,ax
 jnz alias_ready
 mov al,10
 int 0x31
 jc alias_failed
 xchg ax,bx
alias_ready:
 push bx
 push bx
 pop es
 push cs
 pop ds
 cld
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
 mov bp,scratch+slots-stream
 xor di,di
next_token:
 mov bx,256
 call getbit
 jnc literal
 inc bx
 call getbit
 jc relocate
 mov bx,258
 call number
 inc ax
 push ax
 mov bx,298
 call number
 pop cx
 push si
 mov si,di
 sub si,ax
 push ds
 push es
 pop ds
 rep movsb
 pop ds
 pop si
 jmp done_token
literal:
 mov bx,1
litloop:
 call getbit
 adc bx,bx
 or bh,bh
 jz litloop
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
 mov si,CODE_SIZE
 mov di,16
 mov cl,DATA_SIZE
 rep movsb
 mov di,scratch
 xor ax,ax
 mov cx,prob+probcount-scratch
 rep stosb
 pop bx
 push cs
 pop dx
 cmp bx,dx
 je no_alias
 inc ax
 int 0x31
no_alias:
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
 call getbit
 jnc numdone
 inc bx
 call getbit
 adc ax,ax
 inc bx
 jmp numloop
numdone:
 ret
getbit:
 /* CX is decoder scratch: all callers either ignore it or reload the
    match length from the stack. CH is zero on return; entry CX is
    restored by the outer bootstrap. */
 push ax
 mov cx,4
 mov al,[bx+prob]
 cmp dl,al
 jae one
 mov ah,al
 neg ah
 shr ah,cl
 add [bx+prob],ah
 jmp calc
one:
 inc ch
 sub dl,al
 mov ah,al
 shr ah,cl
 sub [bx+prob],ah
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
