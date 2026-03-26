#ifndef TASK_H
#define TASK_H

#include "xil_types.h"

#define MAX_TASKS 10
#define STACK_SIZE_WORDS 256
#define MAX_TASK_PRIORITY 8

typedef enum {
    TASK_READY = 0,
    TASK_RUNNING,
    TASK_BLOCKED,
    TASK_SUSPENDED,
    TASK_TERMINATED
} task_state_t;

typedef struct tcb {
    u32*         stack_ptr;
    u32*         stack_base;
    u8           priority;
    task_state_t task_state;
    u32 tid;
    char taskName[100];
    struct tcb*  next;
    void (*entry)(void*);
    void* arg;
} TCB;

TCB* alloc_task(void);
void free_task(TCB* t);

void task_init_system(void);
void task_create(void (*func)(void*), char*taskName, void* arg, u8 priority);
u32* task_setup_stack(u32* topOfStack, void (*entry)(void*), void* arg);

void task_exit(void);
void task_yield();

#endif
