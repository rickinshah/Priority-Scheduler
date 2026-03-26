.global context_switch
    .global context_restore
    .type context_switch, %function
    .type context_restore, %function

/*
 * void context_switch(TCB* prev, TCB* next)
 * R0 = prev task TCB pointer
 * R1 = next task TCB pointer
 *
 * TCB structure:
 * offset 0: stack_ptr (u32*)
 */

context_switch:
    /* Save current task context */
    /* Push R4-R11 onto current stack (callee-saved registers) */
    PUSH    {R4-R11, LR}

    /* Save current SP to prev->stack_ptr */
    /* prev->stack_ptr is at offset 0 in TCB */
    STR     SP, [R0, #0]

    /* Load next task's stack pointer */
    LDR     SP, [R1, #0]

    /* Restore next task context */
    /* Pop R4-R11 and PC from new stack */
    POP     {R4-R11, PC}


/*
 * void context_restore(TCB* task)
 * R0 = task TCB pointer
 * Used for starting the very first task
 */
context_restore:
    /* Disable interrupts during context restore */
    CPSID   i

    /* Load the task's stack pointer */
    LDR     SP, [R0, #0]

    /* Enable interrupts */
    CPSIE   i

    /* Restore context and jump to task */
    POP     {R4-R11, PC}

    .end
