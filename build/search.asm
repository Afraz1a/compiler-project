; target code for the Citu compiler
; one group of instructions for each quadruple

org 100h


; copy , 8 , - , size
    mov ax, 8
    mov size, ax

; store , 0 , 14 , a
    mov bx, 0
    add bx, bx
    mov ax, 14
    mov [a + bx], ax

; store , 1 , 7 , a
    mov bx, 1
    add bx, bx
    mov ax, 7
    mov [a + bx], ax

; store , 2 , 23 , a
    mov bx, 2
    add bx, bx
    mov ax, 23
    mov [a + bx], ax

; store , 3 , 0 , a
    mov bx, 3
    add bx, bx
    mov ax, 0
    mov [a + bx], ax

; store , 4 , 9 , a
    mov bx, 4
    add bx, bx
    mov ax, 9
    mov [a + bx], ax

; store , 5 , 0 , a
    mov bx, 5
    add bx, bx
    mov ax, 0
    mov [a + bx], ax

; store , 6 , 31 , a
    mov bx, 6
    add bx, bx
    mov ax, 31
    mov [a + bx], ax

; store , 7 , 5 , a
    mov bx, 7
    add bx, bx
    mov ax, 5
    mov [a + bx], ax

; copy , 0 , - , i
    mov ax, 0
    mov i, ax

; neg , 1 , - , t0
    mov ax, 1
    neg ax
    mov t0, ax

; copy , t0 , - , found
    mov ax, t0
    mov found, ax

; label , L0 , - , -
L0:

; lt , i , size , t1
    mov ax, i
    mov bx, size
    cmp ax, bx
    jl yes0
    mov ax, 0
    jmp done0
yes0:
    mov ax, 1
done0:
    mov t1, ax

; iffalse , t1 , L1 , -
    mov ax, t1
    cmp ax, 0
    je L1

; load , a , i , t2
    mov bx, i
    add bx, bx
    mov ax, [a + bx]
    mov t2, ax

; eq , t2 , 0 , t3
    mov ax, t2
    mov bx, 0
    cmp ax, bx
    je yes1
    mov ax, 0
    jmp done1
yes1:
    mov ax, 1
done1:
    mov t3, ax

; iffalse , t3 , L2 , -
    mov ax, t3
    cmp ax, 0
    je L2

; copy , i , - , found
    mov ax, i
    mov found, ax

; goto , L1 , - , -
    jmp L1

; label , L2 , - , -
L2:

; add , i , 1 , t4
    mov ax, i
    mov bx, 1
    add ax, bx
    mov t4, ax

; copy , t4 , - , i
    mov ax, t4
    mov i, ax

; goto , L0 , - , -
    jmp L0

; label , L1 , - , -
L1:

; lt , found , 0 , t5
    mov ax, found
    mov bx, 0
    cmp ax, bx
    jl yes2
    mov ax, 0
    jmp done2
yes2:
    mov ax, 1
done2:
    mov t5, ax

; iffalse , t5 , L3 , -
    mov ax, t5
    cmp ax, 0
    je L3

; write , "no zero in the array" , - , -
    mov dx, offset msg0
    call print_str

; line , - , - , -
    call print_nl

; goto , L4 , - , -
    jmp L4

; label , L3 , - , -
L3:

; write , "first zero at index " , - , -
    mov dx, offset msg1
    call print_str

; write , found , - , -
    mov ax, found
    call print_int

; line , - , - , -
    call print_nl

; label , L4 , - , -
L4:

; stop , - , - , -
    mov ah, 4ch
    int 21h

; printing routines

print_int proc
    push bx
    push cx
    push dx
    mov cx, 0
    mov bx, 10
    cmp ax, 0
    jge pi_digits
    push ax
    mov dl, '-'
    mov ah, 2
    int 21h
    pop ax
    neg ax
pi_digits:
    mov dx, 0
    div bx
    push dx
    inc cx
    cmp ax, 0
    jne pi_digits
pi_write:
    pop dx
    add dl, '0'
    mov ah, 2
    int 21h
    loop pi_write
    pop dx
    pop cx
    pop bx
    ret
print_int endp

print_str proc
    mov ah, 9
    int 21h
    ret
print_str endp

print_nl proc
    mov dl, 13
    mov ah, 2
    int 21h
    mov dl, 10
    mov ah, 2
    int 21h
    ret
print_nl endp

; data

size       dw 0
a          dw 8 dup(0)
i          dw 0
found      dw 0
t0         dw 0
t1         dw 0
t2         dw 0
t3         dw 0
t4         dw 0
t5         dw 0
msg0       db 'no zero in the array$'
msg1       db 'first zero at index $'
