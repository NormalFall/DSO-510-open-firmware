/*
 * Early reset vector for the DSO-510 custom firmware.
 *
 * The bootloader may enter the application with its own stack, so set MSP
 * before touching the stack, then initialise .data/.bss, the FPU and VTOR.
 *
 * The in-app updater jumps here from a FreeRTOS task, where thread mode runs
 * on PSP (CONTROL.SPSEL = 1).  Switch back to MSP first: the .bss zeroing
 * below would otherwise wipe the task stack the CPU is still sitting on.
 */
    .syntax unified
    .thumb
    .text

    .global Reset_Handler
    .type Reset_Handler, %function
Reset_Handler:
    cpsid   i
    movs    r0, #0
    msr     control, r0          /* SPSEL = 0, FPCA = 0: thread mode uses MSP */
    isb
    ldr     r0, =_estack
    msr     msp, r0

    /* Copy .data from flash (LMA) to SRAM (VMA). */
    ldr     r0, =_sidata
    ldr     r1, =_sdata
    ldr     r2, =_edata
1:
    cmp     r1, r2
    bcs     2f
    ldr     r3, [r0], #4
    str     r3, [r1], #4
    b       1b
2:
    /* Copy .ramfunc from flash to SRAM. */
    ldr     r0, =_siramfunc
    ldr     r1, =_sramfunc
    ldr     r2, =_eramfunc
6:
    cmp     r1, r2
    bcs     7f
    ldr     r3, [r0], #4
    str     r3, [r1], #4
    b       6b
7:
    /* Zero .bss. */
    ldr     r0, =_sbss
    ldr     r1, =_ebss
    movs    r2, #0
3:
    cmp     r0, r1
    bcs     4f
    str     r2, [r0], #4
    b       3b
4:
    /* Full FPU access (CP10/CP11). */
    ldr     r0, =0xE000ED88
    ldr     r1, [r0]
    ldr     r2, =0x00F00000
    orr     r1, r1, r2
    str     r1, [r0]

    /* Final vector table at the application base. */
    ldr     r0, =0xE000ED08
    ldr     r1, =0x08007000
    str     r1, [r0]

    bl      main
5:
    b       5b

    .ltorg
    .size Reset_Handler, . - Reset_Handler
