#include "xil_types.h"
#include <stddef.h>
#include "task.h"

typedef struct scheduler{
	void (*callback)(void *);
	void *callbackParameter;
}scheduler;

typedef struct {
	TCB *head;
	TCB *tail;
	u32 length;
} ReadyQueue;

extern volatile u32 sysTickCount;

int initScheduler(scheduler *scheduler,void *callback(void *),void *callBackParameter);
void loadTimer(u32 timerVal);//Specify in us

void push_ready_queue(TCB* task);
TCB* get_next_task(void);
void* scheduler_tick(void*);

/* Assembly context switch functions */
extern void context_switch(TCB* prev, TCB* next);
extern void context_restore(TCB* task);

TCB* get_current_task(void);
void task_delay(u32 ticks);
void remove_from_ready_queue(TCB* t);
