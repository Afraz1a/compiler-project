; target code for the Citu compiler
; one group of instructions for each quadruple

org 100h


; copy , 10 , - , count
    mov ax, 10
    mov count, ax

; store , 0 , 72 , marks
    mov bx, 0
    add bx, bx
    mov ax, 72
    mov [marks + bx], ax

; store , 1 , 48 , marks
    mov bx, 1
    add bx, bx
    mov ax, 48
    mov [marks + bx], ax

; store , 2 , 91 , marks
    mov bx, 2
    add bx, bx
    mov ax, 91
    mov [marks + bx], ax

; store , 3 , 65 , marks
    mov bx, 3
    add bx, bx
    mov ax, 65
    mov [marks + bx], ax

; store , 4 , 33 , marks
    mov bx, 4
    add bx, bx
    mov ax, 33
    mov [marks + bx], ax

; store , 5 , 88 , marks
    mov bx, 5
    add bx, bx
    mov ax, 88
    mov [marks + bx], ax

; store , 6 , 57 , marks
    mov bx, 6
    add bx, bx
    mov ax, 57
    mov [marks + bx], ax

; store , 7 , 79 , marks
    mov bx, 7
    add bx, bx
    mov ax, 79
    mov [marks + bx], ax

; store , 8 , 95 , marks
    mov bx, 8
    add bx, bx
    mov ax, 95
    mov [marks + bx], ax

; store , 9 , 61 , marks
    mov bx, 9
    add bx, bx
    mov ax, 61
    mov [marks + bx], ax

; copy , 32767 , - , lowest
    mov ax, 32767
    mov lowest, ax

; neg , 32768 , - , t0
    mov ax, 32768
    neg ax
    mov t0, ax

; copy , t0 , - , highest
    mov ax, t0
    mov highest, ax

; copy , 0 , - , sum
    mov ax, 0
    mov sum, ax

; copy , 0 , - , passed
    mov ax, 0
    mov passed, ax

; copy , 0 , - , k
    mov ax, 0
    mov k, ax

; label , L0 , - , -
L0:

; lt , k , count , t1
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

; iffalse , t1 , L1 , -
    mov ax, t1
    cmp ax, 0
    je L1

; load , marks , k , t2
    mov bx, k
    add bx, bx
    mov ax, [marks + bx]
    mov t2, ax

; lt , t2 , lowest , t3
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

; iffalse , t3 , L2 , -
    mov ax, t3
    cmp ax, 0
    je L2

; load , marks , k , t4
    mov bx, k
    add bx, bx
    mov ax, [marks + bx]
    mov t4, ax

; copy , t4 , - , lowest
    mov ax, t4
    mov lowest, ax

; label , L2 , - , -
L2:

; load , marks , k , t5
    mov bx, k
    add bx, bx
    mov ax, [marks + bx]
    mov t5, ax

; gt , t5 , highest , t6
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

; iffalse , t6 , L3 , -
    mov ax, t6
    cmp ax, 0
    je L3

; load , marks , k , t7
    mov bx, k
    add bx, bx
    mov ax, [marks + bx]
    mov t7, ax

; copy , t7 , - , highest
    mov ax, t7
    mov highest, ax

; label , L3 , - , -
L3:

; load , marks , k , t8
    mov bx, k
    add bx, bx
    mov ax, [marks + bx]
    mov t8, ax

; add , sum , t8 , t9
    mov ax, sum
    mov bx, t8
    add ax, bx
    mov t9, ax

; copy , t9 , - , sum
    mov ax, t9
    mov sum, ax

; load , marks , k , t10
    mov bx, k
    add bx, bx
    mov ax, [marks + bx]
    mov t10, ax

; ge , t10 , 50 , t11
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

; iffalse , t11 , L4 , -
    mov ax, t11
    cmp ax, 0
    je L4

; add , passed , 1 , t12
    mov ax, passed
    mov bx, 1
    add ax, bx
    mov t12, ax

; copy , t12 , - , passed
    mov ax, t12
    mov passed, ax

; label , L4 , - , -
L4:

; add , k , 1 , t13
    mov ax, k
    mov bx, 1
    add ax, bx
    mov t13, ax

; copy , t13 , - , k
    mov ax, t13
    mov k, ax

; goto , L0 , - , -
    jmp L0

; label , L1 , - , -
L1:

; div , sum , count , t14
    mov ax, sum
    cwd
    mov bx, count
    idiv bx
    mov t14, ax

; copy , t14 , - , mean
    mov ax, t14
    mov mean, ax

; copy , 'F' , - , grade
    mov ax, 'F'
    mov grade, ax

; ge , mean , 80 , t15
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

; iffalse , t15 , L5 , -
    mov ax, t15
    cmp ax, 0
    je L5

; copy , 'A' , - , grade
    mov ax, 'A'
    mov grade, ax

; goto , L6 , - , -
    jmp L6

; label , L5 , - , -
L5:

; ge , mean , 70 , t16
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

; iffalse , t16 , L7 , -
    mov ax, t16
    cmp ax, 0
    je L7

; copy , 'B' , - , grade
    mov ax, 'B'
    mov grade, ax

; goto , L8 , - , -
    jmp L8

; label , L7 , - , -
L7:

; copy , 1 , - , t17
    mov ax, 1
    mov t17, ax

; ge , mean , 60 , t18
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

; iftrue , t18 , L9 , -
    mov ax, t18
    cmp ax, 0
    jne L9

; ge , mean , 55 , t19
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

; iftrue , t19 , L9 , -
    mov ax, t19
    cmp ax, 0
    jne L9

; copy , 0 , - , t17
    mov ax, 0
    mov t17, ax

; label , L9 , - , -
L9:

; iffalse , t17 , L10 , -
    mov ax, t17
    cmp ax, 0
    je L10

; copy , 'C' , - , grade
    mov ax, 'C'
    mov grade, ax

; label , L10 , - , -
L10:

; label , L8 , - , -
L8:

; label , L6 , - , -
L6:

; write , "lowest = " , - , -
    mov dx, offset msg0
    call print_str

; write , lowest , - , -
    mov ax, lowest
    call print_int

; line , - , - , -
    call print_nl

; write , "highest = " , - , -
    mov dx, offset msg1
    call print_str

; write , highest , - , -
    mov ax, highest
    call print_int

; line , - , - , -
    call print_nl

; write , "sum = " , - , -
    mov dx, offset msg2
    call print_str

; write , sum , - , -
    mov ax, sum
    call print_int

; line , - , - , -
    call print_nl

; write , "mean = " , - , -
    mov dx, offset msg3
    call print_str

; write , mean , - , -
    mov ax, mean
    call print_int

; line , - , - , -
    call print_nl

; write , "passed = " , - , -
    mov dx, offset msg4
    call print_str

; write , passed , - , -
    mov ax, passed
    call print_int

; write , " of " , - , -
    mov dx, offset msg5
    call print_str

; write , count , - , -
    mov ax, count
    call print_int

; line , - , - , -
    call print_nl

; write , "grade = " , - , -
    mov dx, offset msg6
    call print_str

; write , grade , - , -
    mov ax, grade
    mov dl, al
    mov ah, 2
    int 21h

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
