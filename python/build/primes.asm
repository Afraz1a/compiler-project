org 100h

    mov ax, 40
    mov limit, ax

    mov ax, 2
    mov n, ax

    mov ax, 0
    mov count, ax

    mov ax, 0
    mov total, ax

L0:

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

    mov ax, t0
    cmp ax, 0
    je L1

    mov ax, 2
    mov d, ax

    mov ax, 1
    mov prime, ax

L2:

    mov ax, d
    mov bx, d
    imul bx
    mov t1, ax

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

    mov ax, t2
    cmp ax, 0
    je L3

    mov ax, n
    cwd
    mov bx, d
    idiv bx
    mov t3, dx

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

    mov ax, t4
    cmp ax, 0
    je L4

    mov ax, 0
    mov prime, ax

    jmp L3

L4:

    mov ax, d
    mov bx, 1
    add ax, bx
    mov t5, ax

    mov ax, t5
    mov d, ax

    jmp L2

L3:

    mov ax, 0
    mov t6, ax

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

    mov ax, t7
    cmp ax, 0
    je L5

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

    mov ax, t9
    cmp ax, 0
    je yes5
    mov ax, 0
    jmp done5
yes5:
    mov ax, 1
done5:
    mov t8, ax

    mov ax, t8
    cmp ax, 0
    je L5

    mov ax, 1
    mov t6, ax

L5:

    mov ax, t6
    cmp ax, 0
    je L6

    mov ax, n
    call print_int

    mov dx, offset msg0
    call print_str

    call print_nl

    mov ax, count
    mov bx, 1
    add ax, bx
    mov t10, ax

    mov ax, t10
    mov count, ax

    mov ax, total
    mov bx, n
    add ax, bx
    mov t11, ax

    mov ax, t11
    mov total, ax

L6:

    mov ax, n
    mov bx, 1
    add ax, bx
    mov t12, ax

    mov ax, t12
    mov n, ax

    jmp L0

L1:

    mov dx, offset msg1
    call print_str

    mov ax, limit
    call print_int

    mov dx, offset msg2
    call print_str

    mov ax, count
    call print_int

    call print_nl

    mov dx, offset msg3
    call print_str

    mov ax, total
    call print_int

    call print_nl

    mov ah, 4ch
    int 21h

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
