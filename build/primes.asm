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
    limit      DW 0
    n          DW 0
    count      DW 0
    total      DD 0
    d          DW 0
    prime      DW 0
    t0         DD 0
    t1         DD 0
    t2         DD 0
    t3         DD 0
    t4         DD 0
    t5         DD 0
    t6         DD 0
    t7         DD 0
    t9         DD 0
    t8         DD 0
    t10        DD 0
    t11        DD 0
    t12        DD 0
    msg0       DB " is prime", '$'
    msg1       DB "primes below ", '$'
    msg2       DB " = ", '$'
    msg3       DB "their sum = ", '$'
    itemp      DD 0

.CODE
MAIN PROC
    MOV AX, @DATA
    MOV DS, AX

; copy , 40 , - , limit
    MOV EAX, 40
    MOV WORD PTR [limit], AX

; copy , 2 , - , n
    MOV EAX, 2
    MOV WORD PTR [n], AX

; copy , 0 , - , count
    MOV EAX, 0
    MOV WORD PTR [count], AX

; copy , 0 , - , total
    MOV EAX, 0
    MOV DWORD PTR [total], EAX

; label , L0 , - , -
L0:

; lt , n , limit , t0
    MOVZX EAX, WORD PTR [n]
    MOVZX EBX, WORD PTR [limit]
    CMP EAX, EBX
    SETB AL
    MOVZX EAX, AL
    MOV DWORD PTR [t0], EAX

; iffalse , t0 , L1 , -
    MOV EAX, DWORD PTR [t0]
    CMP EAX, 0
    JE L1

; copy , 2 , - , d
    MOV EAX, 2
    MOV WORD PTR [d], AX

; copy , 1 , - , prime
    MOV EAX, 1
    MOV WORD PTR [prime], AX

; label , L2 , - , -
L2:

; mul , d , d , t1
    MOVZX EAX, WORD PTR [d]
    MOVZX EBX, WORD PTR [d]
    IMUL EAX, EBX
    MOV DWORD PTR [t1], EAX

; le , t1 , n , t2
    MOV EAX, DWORD PTR [t1]
    MOVZX EBX, WORD PTR [n]
    CMP EAX, EBX
    SETBE AL
    MOVZX EAX, AL
    MOV DWORD PTR [t2], EAX

; iffalse , t2 , L3 , -
    MOV EAX, DWORD PTR [t2]
    CMP EAX, 0
    JE L3

; mod , n , d , t3
    MOVZX EAX, WORD PTR [n]
    MOVZX EBX, WORD PTR [d]
    XOR EDX, EDX
    DIV EBX
    MOV EAX, EDX
    MOV DWORD PTR [t3], EAX

; eq , t3 , 0 , t4
    MOV EAX, DWORD PTR [t3]
    MOV EBX, 0
    CMP EAX, EBX
    SETE AL
    MOVZX EAX, AL
    MOV DWORD PTR [t4], EAX

; iffalse , t4 , L4 , -
    MOV EAX, DWORD PTR [t4]
    CMP EAX, 0
    JE L4

; copy , 0 , - , prime
    MOV EAX, 0
    MOV WORD PTR [prime], AX

; goto , L3 , - , -
    JMP L3

; label , L4 , - , -
L4:

; add , d , 1 , t5
    MOVZX EAX, WORD PTR [d]
    MOV EBX, 1
    ADD EAX, EBX
    MOV DWORD PTR [t5], EAX

; copy , t5 , - , d
    MOV EAX, DWORD PTR [t5]
    MOV WORD PTR [d], AX

; goto , L2 , - , -
    JMP L2

; label , L3 , - , -
L3:

; copy , 0 , - , t6
    MOV EAX, 0
    MOV DWORD PTR [t6], EAX

; eq , prime , 1 , t7
    MOVSX EAX, WORD PTR [prime]
    MOV EBX, 1
    CMP EAX, EBX
    SETE AL
    MOVZX EAX, AL
    MOV DWORD PTR [t7], EAX

; iffalse , t7 , L5 , -
    MOV EAX, DWORD PTR [t7]
    CMP EAX, 0
    JE L5

; eq , n , 1 , t9
    MOVZX EAX, WORD PTR [n]
    MOV EBX, 1
    CMP EAX, EBX
    SETE AL
    MOVZX EAX, AL
    MOV DWORD PTR [t9], EAX

; not , t9 , - , t8
    MOV EAX, DWORD PTR [t9]
    CMP EAX, 0
    SETE AL
    MOVZX EAX, AL
    MOV DWORD PTR [t8], EAX

; iffalse , t8 , L5 , -
    MOV EAX, DWORD PTR [t8]
    CMP EAX, 0
    JE L5

; copy , 1 , - , t6
    MOV EAX, 1
    MOV DWORD PTR [t6], EAX

; label , L5 , - , -
L5:

; iffalse , t6 , L6 , -
    MOV EAX, DWORD PTR [t6]
    CMP EAX, 0
    JE L6

; write , n , - , -
    MOVZX EAX, WORD PTR [n]
    CALL print_int

; write , " is prime" , - , -
    MOV EDX, OFFSET msg0
    CALL print_str

; line , - , - , -
    CALL print_nl

; add , count , 1 , t10
    MOVZX EAX, WORD PTR [count]
    MOV EBX, 1
    ADD EAX, EBX
    MOV DWORD PTR [t10], EAX

; copy , t10 , - , count
    MOV EAX, DWORD PTR [t10]
    MOV WORD PTR [count], AX

; add , total , n , t11
    MOV EAX, DWORD PTR [total]
    MOVZX EBX, WORD PTR [n]
    ADD EAX, EBX
    MOV DWORD PTR [t11], EAX

; copy , t11 , - , total
    MOV EAX, DWORD PTR [t11]
    MOV DWORD PTR [total], EAX

; label , L6 , - , -
L6:

; add , n , 1 , t12
    MOVZX EAX, WORD PTR [n]
    MOV EBX, 1
    ADD EAX, EBX
    MOV DWORD PTR [t12], EAX

; copy , t12 , - , n
    MOV EAX, DWORD PTR [t12]
    MOV WORD PTR [n], AX

; goto , L0 , - , -
    JMP L0

; label , L1 , - , -
L1:

; write , "primes below " , - , -
    MOV EDX, OFFSET msg1
    CALL print_str

; write , limit , - , -
    MOVZX EAX, WORD PTR [limit]
    CALL print_int

; write , " = " , - , -
    MOV EDX, OFFSET msg2
    CALL print_str

; write , count , - , -
    MOVZX EAX, WORD PTR [count]
    CALL print_int

; line , - , - , -
    CALL print_nl

; write , "their sum = " , - , -
    MOV EDX, OFFSET msg3
    CALL print_str

; write , total , - , -
    MOV EAX, DWORD PTR [total]
    CALL print_int

; line , - , - , -
    CALL print_nl

; stop , - , - , -
    MOV AH, 4Ch
    INT 21h
MAIN ENDP
END MAIN
