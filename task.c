#include "task.h"
#include <stddef.h>
#include <string.h>
#include "scheduler.h"

TCB tcb_pool[MAX_TASKS];
u8  tcb_used[MAX_TASKS];
u32 stack_pool[MAX_TASKS][STACK_SIZE_WORDS];
static u32 next_tid = 1;

void task_init_system(void) {
    memset(tcb_pool, 0, sizeof(tcb_pool));
    memset(tcb_used, 0, sizeof(tcb_used));
}

TCB* alloc_task(void) {
    for (int i = 0; i < MAX_TASKS; i++) {
        if (!tcb_used[i]) {
            tcb_used[i] = 1;

            TCB* t = &tcb_pool[i];

            t->stack_base = stack_pool[i];
            return t;
        }
    }
    return NULL;
}

void task_create(void (*func)(void*), char *taskName, void* arg, u8 priority) {
    TCB* task = alloc_task();
    if (!task)
        return;

    task->entry      = func;
    task->arg        = arg;
    task->priority   = priority;
    task->task_state = TASK_READY;
    task->next       = NULL;
    task->stack_ptr  = task_setup_stack(task->stack_base + STACK_SIZE_WORDS, func, arg);
    strncpy(task->taskName, taskName, sizeof(task->taskName));
    task->taskName[sizeof(task->taskName)-1] = '\0';
    task->tid = next_tid++;
    push_ready_queue(task);
}

void free_task(TCB* t)
{
    if (!t)
        return;

    int idx = t - tcb_pool;
    if (idx < 0 || idx >= MAX_TASKS)
        return;

    tcb_used[idx] = 0;

    memset(&tcb_pool[idx], 0, sizeof(TCB));
}

/* Task wrapper - called when task first runs */
void task_wrapper(void)
{
    TCB* current = get_current_task();
    if (current && current->entry) {
        current->entry(current->arg);
    }

    /* If task returns, exit gracefully */
    task_exit();

    /* Should never reach here */
    while(1);
}

u32* task_setup_stack(u32* topOfStack, void (*entry)(void*), void* arg) {
    /* ARM Cortex-A9 stack frame setup
     * Stack grows downward (full descending)
     *
     * Stack frame matches what context_switch PUSH {R4-R11, LR} saves
     */

    u32* sp = topOfStack;

    /* Align stack to 8-byte boundary */
    sp = (u32*)((u32)sp & ~0x7);

    /* The context_switch does: PUSH {R4-R11, LR} and POP {R4-R11, PC}
     * So we need to set up stack as if those registers were pushed
     */

    /* LR - When popped into PC, this is where task will start */
    *(--sp) = (u32)task_wrapper;

    /* R11 */
    *(--sp) = 0x11111111;

    /* R10 */
    *(--sp) = 0x10101010;

    /* R9 */
    *(--sp) = 0x09090909;

    /* R8 */
    *(--sp) = 0x08080808;

    /* R7 */
    *(--sp) = 0x07070707;

    /* R6 */
    *(--sp) = 0x06060606;

    /* R5 */
    *(--sp) = 0x05050505;

    /* R4 */
    *(--sp) = 0x04040404;

    return sp;
}

void task_exit(void)
{
    xil_printf("[TASK] Task exiting\n\r");

    TCB* current = get_current_task();
    if (!current)
        return;

    current->task_state = TASK_TERMINATED;

    remove_from_ready_queue(current);

    free_task(current);

    /* Force a context switch to next task */
    scheduler_tick(NULL);

    /* Should never return here */
    while(1);
}

void task_yield() {
    /* This will trigger the scheduler which performs context switch */
    scheduler_tick(NULL);
}
