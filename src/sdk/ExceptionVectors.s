# MetroTRK vector stubs, adapted from projectPiki/pikmin2's __exception.s.
# The debugger installs these slots at their respective exception offsets.
.include "macros.inc"
.section .init, "ax"
.balign 4

.macro dispatch number
    mtspr 0x111, r2
    mtspr 0x112, r3
    mtspr 0x113, r4
    mfsrr0 r2
    mfsrr1 r4
    mfmsr r3
    ori r3, r3, 0x30
    mtsrr1 r3
    lis r3, TRKInterruptHandler@h
    ori r3, r3, TRKInterruptHandler@l
    mtsrr0 r3
    li r3, \number
    rfi
.endm

.macro vector number
    .org \number
    dispatch \number
.endm

.macro extended_vector number
    .org \number
    mtspr 0x111, r2
    mfcr r2
    mtspr 0x112, r2
    mfmsr r2
    andis. r2, r2, 2
    beq 1f
    mfmsr r2
    xoris r2, r2, 2
    sync
    mtmsr r2
    sync
    mtspr 0x111, r2
1:
    mfspr r2, 0x112
    mtcr r2
    mfspr r2, 0x111
    dispatch \number
.endm

.global gTRKInterruptVectorTable
gTRKInterruptVectorTable:
.global TRKExceptionVectors
.hidden TRKExceptionVectors
.type TRKExceptionVectors, @object
TRKExceptionVectors:
    .asciz "Metrowerks Target Resident Kernel for PowerPC"

    .org 0x100
    b __TRK_reset

    # Machine check also invalidates the faulting instruction and data lines.
    .org 0x200
    mtspr 0x111, r2
    mfsrr0 r2
    icbi 0, r2
    mfdar r2
    dcbi 0, r2
    mfspr r2, 0x111
    dispatch 0x200

    vector 0x300
    vector 0x400
    vector 0x500
    vector 0x600
    vector 0x700
    vector 0x800
    vector 0x900
    vector 0xc00
    vector 0xd00
    vector 0xe00

    .org 0xf00
    b 2f
    vector 0xf20
2:
    dispatch 0xf00

    extended_vector 0x1000
    extended_vector 0x1100
    extended_vector 0x1200
    vector 0x1300
    vector 0x1400
    vector 0x1600
    vector 0x1700
    vector 0x1c00
    vector 0x1d00
    vector 0x1e00
    vector 0x1f00

.global gTRKInterruptVectorTableEnd
gTRKInterruptVectorTableEnd:
.size TRKExceptionVectors, . - TRKExceptionVectors
