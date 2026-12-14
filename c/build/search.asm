org 100h

    mov ax, 8
    mov size, ax

    mov bx, 0
    add bx, bx
    mov ax, 14
    mov [a + bx], ax

    mov bx, 1
    add bx, bx
    mov ax, 7
    mov [a + bx], ax

    mov bx, 2
    add bx, bx
    mov ax, 23
    mov [a + bx], ax

    mov bx, 3
    add bx, bx
    mov ax, 0
    mov [a + bx], ax

    mov bx, 4
    add bx, bx
    mov ax, 9
    mov [a + bx], ax

    mov bx, 5
    add bx, bx
    mov ax, 0
    mov [a + bx], ax

    mov bx, 6
    add bx, bx
    mov ax, 31
    mov [a + bx], ax

    mov bx, 7
    add bx, bx
    mov ax, 5
    mov [a + bx], ax

    mov ax, 0
    mov i, ax

    mov ax, 1
    neg ax
    mov t0, ax

    mov ax, t0
    mov found, ax

L0:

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

    mov ax, t1
    cmp ax, 0
    je L1

    mov bx, i
    add bx, bx
    mov ax, [a + bx]
    mov t2, ax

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

    mov ax, t3
    cmp ax, 0
    je L2

    mov ax, i
    mov found, ax

    jmp L1

L2:

    mov ax, i
    mov bx, 1
    add ax, bx
    mov t4, ax

    mov ax, t4
    mov i, ax

    jmp L0

L1:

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

    mov ax, t5
    cmp ax, 0
    je L3

    mov dx, offset msg0
    call print_str

    call print_nl

    jmp L4

L3:

    mov dx, offset msg1
    call print_str

    mov ax, found
    call print_int

    call print_nl

L4:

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
