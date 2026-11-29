; target code for the Citu compiler
; one group of instructions per quadruple

.386
.MODEL SMALL
.STACK 100h

EXTRN print_int:PROC
EXTRN print_real:PROC
EXTRN print_str:PROC
EXTRN print_nl:PROC

.DATA
    size       DD 0
    a          DD 8 DUP(0)
    i          DD 0
    found      DD 0
    t0         DD 0
    t1         DD 0
    t2         DD 0
    t3         DD 0
    t4         DD 0
    t5         DD 0
    msg0       DB "no zero in the array", '$'
    msg1       DB "first zero at index ", '$'
    itemp      DD 0

.CODE
MAIN PROC
    MOV AX, @DATA
    MOV DS, AX

; copy , 8 , - , size
    MOV EAX, 8
    MOV DWORD PTR [size], EAX

; store , 0 , 14 , a
    MOV EBX, 0
    MOV EAX, 14
    MOV DWORD PTR [a + EBX*4], EAX

; store , 1 , 7 , a
    MOV EBX, 1
    MOV EAX, 7
    MOV DWORD PTR [a + EBX*4], EAX

; store , 2 , 23 , a
    MOV EBX, 2
    MOV EAX, 23
    MOV DWORD PTR [a + EBX*4], EAX

; store , 3 , 0 , a
    MOV EBX, 3
    MOV EAX, 0
    MOV DWORD PTR [a + EBX*4], EAX

; store , 4 , 9 , a
    MOV EBX, 4
    MOV EAX, 9
    MOV DWORD PTR [a + EBX*4], EAX

; store , 5 , 0 , a
    MOV EBX, 5
    MOV EAX, 0
    MOV DWORD PTR [a + EBX*4], EAX

; store , 6 , 31 , a
    MOV EBX, 6
    MOV EAX, 31
    MOV DWORD PTR [a + EBX*4], EAX

; store , 7 , 5 , a
    MOV EBX, 7
    MOV EAX, 5
    MOV DWORD PTR [a + EBX*4], EAX

; copy , 0 , - , i
    MOV EAX, 0
    MOV DWORD PTR [i], EAX

; neg , 1 , - , t0
    MOV EAX, 1
    NEG EAX
    MOV DWORD PTR [t0], EAX

; copy , t0 , - , found
    MOV EAX, DWORD PTR [t0]
    MOV DWORD PTR [found], EAX

; label , L0 , - , -
L0:

; lt , i , size , t1
    MOV EAX, DWORD PTR [i]
    MOV EBX, DWORD PTR [size]
    CMP EAX, EBX
    SETL AL
    MOVZX EAX, AL
    MOV DWORD PTR [t1], EAX

; iffalse , t1 , L1 , -
    MOV EAX, DWORD PTR [t1]
    CMP EAX, 0
    JE L1

; load , a , i , t2
    MOV EBX, DWORD PTR [i]
    MOV EAX, DWORD PTR [a + EBX*4]
    MOV DWORD PTR [t2], EAX

; eq , t2 , 0 , t3
    MOV EAX, DWORD PTR [t2]
    MOV EBX, 0
    CMP EAX, EBX
    SETE AL
    MOVZX EAX, AL
    MOV DWORD PTR [t3], EAX

; iffalse , t3 , L2 , -
    MOV EAX, DWORD PTR [t3]
    CMP EAX, 0
    JE L2

; copy , i , - , found
    MOV EAX, DWORD PTR [i]
    MOV DWORD PTR [found], EAX

; goto , L1 , - , -
    JMP L1

; label , L2 , - , -
L2:

; add , i , 1 , t4
    MOV EAX, DWORD PTR [i]
    MOV EBX, 1
    ADD EAX, EBX
    MOV DWORD PTR [t4], EAX

; copy , t4 , - , i
    MOV EAX, DWORD PTR [t4]
    MOV DWORD PTR [i], EAX

; goto , L0 , - , -
    JMP L0

; label , L1 , - , -
L1:

; lt , found , 0 , t5
    MOV EAX, DWORD PTR [found]
    MOV EBX, 0
    CMP EAX, EBX
    SETL AL
    MOVZX EAX, AL
    MOV DWORD PTR [t5], EAX

; iffalse , t5 , L3 , -
    MOV EAX, DWORD PTR [t5]
    CMP EAX, 0
    JE L3

; write , "no zero in the array" , - , -
    MOV EDX, OFFSET msg0
    CALL print_str

; line , - , - , -
    CALL print_nl

; goto , L4 , - , -
    JMP L4

; label , L3 , - , -
L3:

; write , "first zero at index " , - , -
    MOV EDX, OFFSET msg1
    CALL print_str

; write , found , - , -
    MOV EAX, DWORD PTR [found]
    CALL print_int

; line , - , - , -
    CALL print_nl

; label , L4 , - , -
L4:

; stop , - , - , -
    MOV AH, 4Ch
    INT 21h
MAIN ENDP
END MAIN
