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
    count      DD 0
    marks      DW 10 DUP(0)
    lowest     DW 0
    highest    DW 0
    sum        DD 0
    passed     DD 0
    k          DD 0
    mean       DQ 0.0
    grade      DB 0
    t0         DD 0
    t1         DD 0
    t2         DW 0
    t3         DD 0
    t4         DW 0
    t5         DW 0
    t6         DD 0
    t7         DW 0
    t8         DW 0
    t9         DD 0
    t10        DW 0
    t11        DD 0
    t12        DD 0
    t13        DD 0
    t14        DQ 0.0
    t15        DQ 0.0
    t16        DD 0
    t17        DD 0
    t18        DD 0
    t19        DD 0
    t20        DD 0
    c0         DQ 1.0
    c1         DQ 80.0
    c2         DQ 70.0
    c3         DQ 60.0
    c4         DQ 55.0
    msg0       DB "lowest = ", '$'
    msg1       DB "highest = ", '$'
    msg2       DB "sum = ", '$'
    msg3       DB "mean = ", '$'
    msg4       DB "passed = ", '$'
    msg5       DB " of ", '$'
    msg6       DB "grade = ", '$'
    itemp      DD 0

.CODE
MAIN PROC
    MOV AX, @DATA
    MOV DS, AX

; copy , 10 , - , count
    MOV EAX, 10
    MOV DWORD PTR [count], EAX

; store , 0 , 72 , marks
    MOV EBX, 0
    MOV EAX, 72
    MOV WORD PTR [marks + EBX*2], AX

; store , 1 , 48 , marks
    MOV EBX, 1
    MOV EAX, 48
    MOV WORD PTR [marks + EBX*2], AX

; store , 2 , 91 , marks
    MOV EBX, 2
    MOV EAX, 91
    MOV WORD PTR [marks + EBX*2], AX

; store , 3 , 65 , marks
    MOV EBX, 3
    MOV EAX, 65
    MOV WORD PTR [marks + EBX*2], AX

; store , 4 , 33 , marks
    MOV EBX, 4
    MOV EAX, 33
    MOV WORD PTR [marks + EBX*2], AX

; store , 5 , 88 , marks
    MOV EBX, 5
    MOV EAX, 88
    MOV WORD PTR [marks + EBX*2], AX

; store , 6 , 57 , marks
    MOV EBX, 6
    MOV EAX, 57
    MOV WORD PTR [marks + EBX*2], AX

; store , 7 , 79 , marks
    MOV EBX, 7
    MOV EAX, 79
    MOV WORD PTR [marks + EBX*2], AX

; store , 8 , 95 , marks
    MOV EBX, 8
    MOV EAX, 95
    MOV WORD PTR [marks + EBX*2], AX

; store , 9 , 61 , marks
    MOV EBX, 9
    MOV EAX, 61
    MOV WORD PTR [marks + EBX*2], AX

; copy , 32767 , - , lowest
    MOV EAX, 32767
    MOV WORD PTR [lowest], AX

; neg , 32768 , - , t0
    MOV EAX, 32768
    NEG EAX
    MOV DWORD PTR [t0], EAX

; copy , t0 , - , highest
    MOV EAX, DWORD PTR [t0]
    MOV WORD PTR [highest], AX

; copy , 0 , - , sum
    MOV EAX, 0
    MOV DWORD PTR [sum], EAX

; copy , 0 , - , passed
    MOV EAX, 0
    MOV DWORD PTR [passed], EAX

; copy , 0 , - , k
    MOV EAX, 0
    MOV DWORD PTR [k], EAX

; label , L0 , - , -
L0:

; lt , k , count , t1
    MOV EAX, DWORD PTR [k]
    MOV EBX, DWORD PTR [count]
    CMP EAX, EBX
    SETL AL
    MOVZX EAX, AL
    MOV DWORD PTR [t1], EAX

; iffalse , t1 , L1 , -
    MOV EAX, DWORD PTR [t1]
    CMP EAX, 0
    JE L1

; load , marks , k , t2
    MOV EBX, DWORD PTR [k]
    MOVSX EAX, WORD PTR [marks + EBX*2]
    MOV WORD PTR [t2], AX

; lt , t2 , lowest , t3
    MOVSX EAX, WORD PTR [t2]
    MOVSX EBX, WORD PTR [lowest]
    CMP EAX, EBX
    SETL AL
    MOVZX EAX, AL
    MOV DWORD PTR [t3], EAX

; iffalse , t3 , L2 , -
    MOV EAX, DWORD PTR [t3]
    CMP EAX, 0
    JE L2

; load , marks , k , t4
    MOV EBX, DWORD PTR [k]
    MOVSX EAX, WORD PTR [marks + EBX*2]
    MOV WORD PTR [t4], AX

; copy , t4 , - , lowest
    MOVSX EAX, WORD PTR [t4]
    MOV WORD PTR [lowest], AX

; label , L2 , - , -
L2:

; load , marks , k , t5
    MOV EBX, DWORD PTR [k]
    MOVSX EAX, WORD PTR [marks + EBX*2]
    MOV WORD PTR [t5], AX

; gt , t5 , highest , t6
    MOVSX EAX, WORD PTR [t5]
    MOVSX EBX, WORD PTR [highest]
    CMP EAX, EBX
    SETG AL
    MOVZX EAX, AL
    MOV DWORD PTR [t6], EAX

; iffalse , t6 , L3 , -
    MOV EAX, DWORD PTR [t6]
    CMP EAX, 0
    JE L3

; load , marks , k , t7
    MOV EBX, DWORD PTR [k]
    MOVSX EAX, WORD PTR [marks + EBX*2]
    MOV WORD PTR [t7], AX

; copy , t7 , - , highest
    MOVSX EAX, WORD PTR [t7]
    MOV WORD PTR [highest], AX

; label , L3 , - , -
L3:

; load , marks , k , t8
    MOV EBX, DWORD PTR [k]
    MOVSX EAX, WORD PTR [marks + EBX*2]
    MOV WORD PTR [t8], AX

; add , sum , t8 , t9
    MOV EAX, DWORD PTR [sum]
    MOVSX EBX, WORD PTR [t8]
    ADD EAX, EBX
    MOV DWORD PTR [t9], EAX

; copy , t9 , - , sum
    MOV EAX, DWORD PTR [t9]
    MOV DWORD PTR [sum], EAX

; load , marks , k , t10
    MOV EBX, DWORD PTR [k]
    MOVSX EAX, WORD PTR [marks + EBX*2]
    MOV WORD PTR [t10], AX

; ge , t10 , 50 , t11
    MOVSX EAX, WORD PTR [t10]
    MOV EBX, 50
    CMP EAX, EBX
    SETGE AL
    MOVZX EAX, AL
    MOV DWORD PTR [t11], EAX

; iffalse , t11 , L4 , -
    MOV EAX, DWORD PTR [t11]
    CMP EAX, 0
    JE L4

; add , passed , 1 , t12
    MOV EAX, DWORD PTR [passed]
    MOV EBX, 1
    ADD EAX, EBX
    MOV DWORD PTR [t12], EAX

; copy , t12 , - , passed
    MOV EAX, DWORD PTR [t12]
    MOV DWORD PTR [passed], EAX

; label , L4 , - , -
L4:

; add , k , 1 , t13
    MOV EAX, DWORD PTR [k]
    MOV EBX, 1
    ADD EAX, EBX
    MOV DWORD PTR [t13], EAX

; copy , t13 , - , k
    MOV EAX, DWORD PTR [t13]
    MOV DWORD PTR [k], EAX

; goto , L0 , - , -
    JMP L0

; label , L1 , - , -
L1:

; mul , sum , 1.0 , t14
    MOV EAX, DWORD PTR [sum]
    MOV DWORD PTR [itemp], EAX
    FILD DWORD PTR [itemp]
    FLD QWORD PTR [c0]
    FMULP ST(1), ST
    FSTP QWORD PTR [t14]

; div , t14 , count , t15
    FLD QWORD PTR [t14]
    MOV EAX, DWORD PTR [count]
    MOV DWORD PTR [itemp], EAX
    FILD DWORD PTR [itemp]
    FDIVP ST(1), ST
    FSTP QWORD PTR [t15]

; copy , t15 , - , mean
    FLD QWORD PTR [t15]
    FSTP QWORD PTR [mean]

; copy , 'F' , - , grade
    MOV EAX, 'F'
    MOV BYTE PTR [grade], AL

; ge , mean , 80.0 , t16
    FLD QWORD PTR [c1]
    FLD QWORD PTR [mean]
    FCOMPP
    FSTSW AX
    SAHF
    SETAE AL
    MOVZX EAX, AL
    MOV DWORD PTR [t16], EAX

; iffalse , t16 , L5 , -
    MOV EAX, DWORD PTR [t16]
    CMP EAX, 0
    JE L5

; copy , 'A' , - , grade
    MOV EAX, 'A'
    MOV BYTE PTR [grade], AL

; goto , L6 , - , -
    JMP L6

; label , L5 , - , -
L5:

; ge , mean , 70.0 , t17
    FLD QWORD PTR [c2]
    FLD QWORD PTR [mean]
    FCOMPP
    FSTSW AX
    SAHF
    SETAE AL
    MOVZX EAX, AL
    MOV DWORD PTR [t17], EAX

; iffalse , t17 , L7 , -
    MOV EAX, DWORD PTR [t17]
    CMP EAX, 0
    JE L7

; copy , 'B' , - , grade
    MOV EAX, 'B'
    MOV BYTE PTR [grade], AL

; goto , L8 , - , -
    JMP L8

; label , L7 , - , -
L7:

; copy , 1 , - , t18
    MOV EAX, 1
    MOV DWORD PTR [t18], EAX

; ge , mean , 60.0 , t19
    FLD QWORD PTR [c3]
    FLD QWORD PTR [mean]
    FCOMPP
    FSTSW AX
    SAHF
    SETAE AL
    MOVZX EAX, AL
    MOV DWORD PTR [t19], EAX

; iftrue , t19 , L9 , -
    MOV EAX, DWORD PTR [t19]
    CMP EAX, 0
    JNE L9

; ge , mean , 55.0 , t20
    FLD QWORD PTR [c4]
    FLD QWORD PTR [mean]
    FCOMPP
    FSTSW AX
    SAHF
    SETAE AL
    MOVZX EAX, AL
    MOV DWORD PTR [t20], EAX

; iftrue , t20 , L9 , -
    MOV EAX, DWORD PTR [t20]
    CMP EAX, 0
    JNE L9

; copy , 0 , - , t18
    MOV EAX, 0
    MOV DWORD PTR [t18], EAX

; label , L9 , - , -
L9:

; iffalse , t18 , L10 , -
    MOV EAX, DWORD PTR [t18]
    CMP EAX, 0
    JE L10

; copy , 'C' , - , grade
    MOV EAX, 'C'
    MOV BYTE PTR [grade], AL

; label , L10 , - , -
L10:

; label , L8 , - , -
L8:

; label , L6 , - , -
L6:

; write , "lowest = " , - , -
    MOV EDX, OFFSET msg0
    CALL print_str

; write , lowest , - , -
    MOVSX EAX, WORD PTR [lowest]
    CALL print_int

; line , - , - , -
    CALL print_nl

; write , "highest = " , - , -
    MOV EDX, OFFSET msg1
    CALL print_str

; write , highest , - , -
    MOVSX EAX, WORD PTR [highest]
    CALL print_int

; line , - , - , -
    CALL print_nl

; write , "sum = " , - , -
    MOV EDX, OFFSET msg2
    CALL print_str

; write , sum , - , -
    MOV EAX, DWORD PTR [sum]
    CALL print_int

; line , - , - , -
    CALL print_nl

; write , "mean = " , - , -
    MOV EDX, OFFSET msg3
    CALL print_str

; write , mean , - , -
    FLD QWORD PTR [mean]
    CALL print_real

; line , - , - , -
    CALL print_nl

; write , "passed = " , - , -
    MOV EDX, OFFSET msg4
    CALL print_str

; write , passed , - , -
    MOV EAX, DWORD PTR [passed]
    CALL print_int

; write , " of " , - , -
    MOV EDX, OFFSET msg5
    CALL print_str

; write , count , - , -
    MOV EAX, DWORD PTR [count]
    CALL print_int

; line , - , - , -
    CALL print_nl

; write , "grade = " , - , -
    MOV EDX, OFFSET msg6
    CALL print_str

; write , grade , - , -
    MOVSX EAX, BYTE PTR [grade]
    CALL print_int

; line , - , - , -
    CALL print_nl

; stop , - , - , -
    MOV AH, 4Ch
    INT 21h
MAIN ENDP
END MAIN
