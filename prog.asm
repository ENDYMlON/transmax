ORG 8000H
str0: DB 'No real roots\n', 0
str1: DB 'One root\n', 0
str2: DB 'Two roots\n', 0
ORG 0
LXI H, 0
SPHL
CALL main
END
@MULT:
; Code for MULT library function
@PRINT:
; Code for PRINT library function
sqRoots:
    LXI B, 0
    PUSH B
    LXI B, 0
    PUSH B
    LXI B, 0
    PUSH B
    LXI B, 0
    PUSH B
    LXI B, 0
    PUSH B
    LXI B, 0
    PUSH B
    LXI B, 0
    PUSH B
; (MUL, 2, 2, 5)
    LXI H, 18
    DAD SP
    MOV A, M
    MOV B, A
    LXI H, 18
    DAD SP
    MOV A, M
    CALL @MULT
    LXI H, 10
    DAD SP
    MOV M, A
; (MUL, '4', 1, 6)
    LXI H, 20
    DAD SP
    MOV A, M
    MOV B, A
    MVI A, 4
    CALL @MULT
    LXI H, 8
    DAD SP
    MOV M, A
; (MUL, 6, 3, 7)
    LXI H, 16
    DAD SP
    MOV A, M
    MOV B, A
    LXI H, 8
    DAD SP
    MOV A, M
    CALL @MULT
    LXI H, 6
    DAD SP
    MOV M, A
; (SUB, 5, 7, 8)
    LXI H, 6
    DAD SP
    MOV A, M
    MOV B, A
    LXI H, 10
    DAD SP
    MOV A, M
    SUB B
    LXI H, 4
    DAD SP
    MOV M, A
; (MOV, 8, 4)
    LXI H, 4
    DAD SP
    MOV A, M
    LXI H, 12
    DAD SP
    MOV M, A
; (LT, 4, '0', 9)
    MVI A, 0
    MOV B, A
    LXI H, 12
    DAD SP
    MOV A, M
    CMP B
    JC cmp_true_0
    MVI A, 0
    JMP cmp_end_0
cmp_true_0:
    MVI A, 1
cmp_end_0:
    LXI H, 2
    DAD SP
    MOV M, A
; (EQ, 9, '0', L1)
    MVI A, 0
    MOV B, A
    LXI H, 2
    DAD SP
    MOV A, M
    CMP B
    JZ L1
; (OUT, 0, )
    LXI H, str0
    CALL @PRINT
; (JMP, , , L2)
    JMP L2
L1:
; (EQ, 4, '0', 10)
    MVI A, 0
    MOV B, A
    LXI H, 12
    DAD SP
    MOV A, M
    CMP B
    JZ cmp_true_1
    MVI A, 0
    JMP cmp_end_1
cmp_true_1:
    MVI A, 1
cmp_end_1:
    LXI H, 0
    DAD SP
    MOV M, A
; (EQ, 10, '0', L3)
    MVI A, 0
    MOV B, A
    LXI H, 0
    DAD SP
    MOV A, M
    CMP B
    JZ L3
; (OUT, 1, )
    LXI H, str1
    CALL @PRINT
; (JMP, , , L4)
    JMP L4
L3:
; (OUT, 2, )
    LXI H, str2
    CALL @PRINT
L4:
L2:
; (RET, , , 4)
    LXI H, 12
    DAD SP
    MOV A, M
    LXI H, 14
    DAD SP
    SPHL
    RET
main:
    LXI B, 0
    PUSH B
    LXI B, 0
    PUSH B
    LXI B, 0
    PUSH B
    LXI B, 0
    PUSH B
    LXI B, 0
    PUSH B
; (IN, , 12)
    IN 0
    LXI H, 8
    DAD SP
    MOV M, A
; (IN, , 13)
    IN 0
    LXI H, 6
    DAD SP
    MOV M, A
; (IN, , 14)
    IN 0
    LXI H, 4
    DAD SP
    MOV M, A
; (PARAM, , , 12)
    LXI H, 8
    DAD SP
    MOV A, M
    MOV B, A
    MVI C, 0
    PUSH B
; (PARAM, , , 13)
    LXI H, 6
    DAD SP
    MOV A, M
    MOV B, A
    MVI C, 0
    PUSH B
; (PARAM, , , 14)
    LXI H, 4
    DAD SP
    MOV A, M
    MOV B, A
    MVI C, 0
    PUSH B
; (CALL, 0, , 16)
    CALL sqRoots
    LXI H, 0
    DAD SP
    MOV M, A
; (MOV, 16, 15)
    LXI H, 0
    DAD SP
    MOV A, M
    LXI H, 2
    DAD SP
    MOV M, A
; (RET, , , '0')
    MVI A, 0
    LXI H, 10
    DAD SP
    SPHL
    RET
