org 100h

    mov ax, 10
    mov count, ax

    mov bx, 0
    add bx, bx
    mov ax, 72
    mov [marks + bx], ax

    mov bx, 1
    add bx, bx
    mov ax, 48
    mov [marks + bx], ax

    mov bx, 2
    add bx, bx
    mov ax, 91
    mov [marks + bx], ax

    mov bx, 3
    add bx, bx
    mov ax, 65
    mov [marks + bx], ax

    mov bx, 4
    add bx, bx
    mov ax, 33
    mov [marks + bx], ax

    mov bx, 5
    add bx, bx
    mov ax, 88
    mov [marks + bx], ax

    mov bx, 6
    add bx, bx
    mov ax, 57
    mov [marks + bx], ax

    mov bx, 7
    add bx, bx
    mov ax, 79
    mov [marks + bx], ax

    mov bx, 8
    add bx, bx
    mov ax, 95
    mov [marks + bx], ax

    mov bx, 9
    add bx, bx
    mov ax, 61
    mov [marks + bx], ax

    mov ax, 32767
    mov lowest, ax

    mov ax, 32768
    neg ax
    mov t0, ax

    mov ax, t0
    mov highest, ax

    mov ax, 0
    mov sum, ax

    mov ax, 0
    mov passed, ax

    mov ax, 0
    mov k, ax

L0:

    mov ax, k
    mov bx, count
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

    mov bx, k
    add bx, bx
    mov ax, [marks + bx]
    mov t2, ax

    mov ax, t2
    mov bx, lowest
    cmp ax, bx
    jl yes1
    mov ax, 0
    jmp done1
yes1:
    mov ax, 1
done1:
    mov t3, ax

    mov ax, t3
    cmp ax, 0
    je L2

    mov bx, k
    add bx, bx
    mov ax, [marks + bx]
    mov t4, ax

    mov ax, t4
    mov lowest, ax

L2:

    mov bx, k
    add bx, bx
    mov ax, [marks + bx]
    mov t5, ax

    mov ax, t5
    mov bx, highest
    cmp ax, bx
    jg yes2
    mov ax, 0
    jmp done2
yes2:
    mov ax, 1
done2:
    mov t6, ax

    mov ax, t6
    cmp ax, 0
    je L3

    mov bx, k
    add bx, bx
    mov ax, [marks + bx]
    mov t7, ax

    mov ax, t7
    mov highest, ax

L3:

    mov bx, k
    add bx, bx
    mov ax, [marks + bx]
    mov t8, ax

    mov ax, sum
    mov bx, t8
    add ax, bx
    mov t9, ax

    mov ax, t9
    mov sum, ax

    mov bx, k
    add bx, bx
    mov ax, [marks + bx]
    mov t10, ax

    mov ax, t10
    mov bx, 50
    cmp ax, bx
    jge yes3
    mov ax, 0
    jmp done3
yes3:
    mov ax, 1
done3:
    mov t11, ax

    mov ax, t11
    cmp ax, 0
    je L4

    mov ax, passed
    mov bx, 1
    add ax, bx
    mov t12, ax

    mov ax, t12
    mov passed, ax

L4:

    mov ax, k
    mov bx, 1
    add ax, bx
    mov t13, ax

    mov ax, t13
    mov k, ax

    jmp L0

L1:

    mov ax, sum
    cwd
    mov bx, count
    idiv bx
    mov t14, ax

    mov ax, t14
    mov mean, ax

    mov ax, 'F'
    mov grade, ax

    mov ax, mean
    mov bx, 80
    cmp ax, bx
    jge yes4
    mov ax, 0
    jmp done4
yes4:
    mov ax, 1
done4:
    mov t15, ax

    mov ax, t15
    cmp ax, 0
    je L5

    mov ax, 'A'
    mov grade, ax

    jmp L6

L5:

    mov ax, mean
    mov bx, 70
    cmp ax, bx
    jge yes5
    mov ax, 0
    jmp done5
yes5:
    mov ax, 1
done5:
    mov t16, ax

    mov ax, t16
    cmp ax, 0
    je L7

    mov ax, 'B'
    mov grade, ax

    jmp L8

L7:

    mov ax, 1
    mov t17, ax

    mov ax, mean
    mov bx, 60
    cmp ax, bx
    jge yes6
    mov ax, 0
    jmp done6
yes6:
    mov ax, 1
done6:
    mov t18, ax

    mov ax, t18
    cmp ax, 0
    jne L9

    mov ax, mean
    mov bx, 55
    cmp ax, bx
    jge yes7
    mov ax, 0
    jmp done7
yes7:
    mov ax, 1
done7:
    mov t19, ax

    mov ax, t19
    cmp ax, 0
    jne L9

    mov ax, 0
    mov t17, ax

L9:

    mov ax, t17
    cmp ax, 0
    je L10

    mov ax, 'C'
    mov grade, ax

L10:

L8:

L6:

    mov dx, offset msg0
    call print_str

    mov ax, lowest
    call print_int

    call print_nl

    mov dx, offset msg1
    call print_str

    mov ax, highest
    call print_int

    call print_nl

    mov dx, offset msg2
    call print_str

    mov ax, sum
    call print_int

    call print_nl

    mov dx, offset msg3
    call print_str

    mov ax, mean
    call print_int

    call print_nl

    mov dx, offset msg4
    call print_str

    mov ax, passed
    call print_int

    mov dx, offset msg5
    call print_str

    mov ax, count
    call print_int

    call print_nl

    mov dx, offset msg6
    call print_str

    mov ax, grade
    mov dl, al
    mov ah, 2
    int 21h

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

count      dw 0
marks      dw 10 dup(0)
lowest     dw 0
highest    dw 0
sum        dw 0
passed     dw 0
k          dw 0
mean       dw 0
grade      dw 0
t0         dw 0
t1         dw 0
t2         dw 0
t3         dw 0
t4         dw 0
t5         dw 0
t6         dw 0
t7         dw 0
t8         dw 0
t9         dw 0
t10        dw 0
t11        dw 0
t12        dw 0
t13        dw 0
t14        dw 0
t15        dw 0
t16        dw 0
t17        dw 0
t18        dw 0
t19        dw 0
msg0       db 'lowest = $'
msg1       db 'highest = $'
msg2       db 'sum = $'
msg3       db 'mean = $'
msg4       db 'passed = $'
msg5       db ' of $'
msg6       db 'grade = $'
