; target code for the Citu compiler
; one group of instructions for each quadruple

org 100h


; copy , 40 , - , limit
    mov ax, 40
    mov limit, ax

; copy , 2 , - , n
    mov ax, 2
    mov n, ax

; copy , 0 , - , count
    mov ax, 0
    mov count, ax

; copy , 0 , - , total
    mov ax, 0
    mov total, ax

; label , L0 , - , -
L0:

; lt , n , limit , t0
    mov ax, n
    mov bx, limit
    cmp ax, bx
    jl yes0
    mov ax, 0
    jmp done0
yes0:
    mov ax, 1
done0:
    mov t0, ax

; iffalse , t0 , L1 , -
    mov ax, t0
    cmp ax, 0
    je L1

; copy , 2 , - , d
    mov ax, 2
    mov d, ax

; copy , 1 , - , prime
    mov ax, 1
    mov prime, ax

; label , L2 , - , -
L2:

; mul , d , d , t1
    mov ax, d
    mov bx, d
    imul bx
    mov t1, ax

; le , t1 , n , t2
    mov ax, t1
    mov bx, n
    cmp ax, bx
    jle yes1
    mov ax, 0
    jmp done1
yes1:
    mov ax, 1
done1:
    mov t2, ax

; iffalse , t2 , L3 , -
    mov ax, t2
    cmp ax, 0
    je L3

; mod , n , d , t3
    mov ax, n
    cwd
    mov bx, d
    idiv bx
    mov t3, dx

; eq , t3 , 0 , t4
    mov ax, t3
    mov bx, 0
    cmp ax, bx
    je yes2
    mov ax, 0
    jmp done2
yes2:
    mov ax, 1
done2:
    mov t4, ax

; iffalse , t4 , L4 , -
    mov ax, t4
    cmp ax, 0
    je L4

; copy , 0 , - , prime
    mov ax, 0
    mov prime, ax

; goto , L3 , - , -
    jmp L3

; label , L4 , - , -
L4:

; add , d , 1 , t5
    mov ax, d
    mov bx, 1
    add ax, bx
    mov t5, ax

; copy , t5 , - , d
    mov ax, t5
    mov d, ax

; goto , L2 , - , -
    jmp L2

; label , L3 , - , -
L3:

; copy , 0 , - , t6
    mov ax, 0
    mov t6, ax

; eq , prime , 1 , t7
    mov ax, prime
    mov bx, 1
    cmp ax, bx
    je yes3
    mov ax, 0
    jmp done3
yes3:
    mov ax, 1
done3:
    mov t7, ax

; iffalse , t7 , L5 , -
    mov ax, t7
    cmp ax, 0
    je L5

; eq , n , 1 , t9
    mov ax, n
    mov bx, 1
    cmp ax, bx
    je yes4
    mov ax, 0
    jmp done4
yes4:
    mov ax, 1
done4:
    mov t9, ax

; not , t9 , - , t8
    mov ax, t9
    cmp ax, 0
    je yes5
    mov ax, 0
    jmp done5
yes5:
    mov ax, 1
done5:
    mov t8, ax

; iffalse , t8 , L5 , -
    mov ax, t8
    cmp ax, 0
    je L5

; copy , 1 , - , t6
    mov ax, 1
    mov t6, ax

; label , L5 , - , -
L5:

; iffalse , t6 , L6 , -
    mov ax, t6
    cmp ax, 0
    je L6

; write , n , - , -
    mov ax, n
    call print_int

; write , " is prime" , - , -
    mov dx, offset msg0
    call print_str

; line , - , - , -
    call print_nl

; add , count , 1 , t10
    mov ax, count
    mov bx, 1
    add ax, bx
    mov t10, ax

; copy , t10 , - , count
    mov ax, t10
    mov count, ax

; add , total , n , t11
    mov ax, total
    mov bx, n
    add ax, bx
    mov t11, ax

; copy , t11 , - , total
    mov ax, t11
    mov total, ax

; label , L6 , - , -
L6:

; add , n , 1 , t12
    mov ax, n
    mov bx, 1
    add ax, bx
    mov t12, ax

; copy , t12 , - , n
    mov ax, t12
    mov n, ax

; goto , L0 , - , -
    jmp L0

; label , L1 , - , -
L1:

; write , "primes below " , - , -
    mov dx, offset msg1
    call print_str

; write , limit , - , -
    mov ax, limit
    call print_int

; write , " = " , - , -
    mov dx, offset msg2
    call print_str

; write , count , - , -
    mov ax, count
    call print_int

; line , - , - , -
    call print_nl

; write , "their sum = " , - , -
    mov dx, offset msg3
    call print_str

; write , total , - , -
    mov ax, total
    call print_int

; line , - , - , -
    call print_nl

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

limit      dw 0
n          dw 0
count      dw 0
total      dw 0
d          dw 0
prime      dw 0
t0         dw 0
t1         dw 0
t2         dw 0
t3         dw 0
t4         dw 0
t5         dw 0
t6         dw 0
t7         dw 0
t9         dw 0
t8         dw 0
t10        dw 0
t11        dw 0
t12        dw 0
msg0       db ' is prime$'
msg1       db 'primes below $'
msg2       db ' = $'
msg3       db 'their sum = $'
