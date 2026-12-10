    PUSH 2
    PUSH 3
    MUL
    PUSH 4
    ADD
    STORE x
    LOAD x
    PUSH 1
    MUL
    PUSH 0
    ADD
    STORE y
    PUSH 5
    PUSH 3
    GT
    JZ L0
    LOAD x
    LOAD y
    ADD
    PRINT
    JMP L1
L0:
    PUSH 0
    PRINT
L1:
L2:
    PUSH 0
    JZ L3
    PUSH 999
    PRINT
    JMP L2
L3:
    LOAD y
    PUSH 0
    MUL
    PUSH 7
    ADD
    PRINT
    HALT
