#include "xparameters.h"
#include "xscugic.h"
#include "xil_exception.h"
#include "scheduler.h"
#include <stdio.h>

#define TIMERBase XPAR_RTSTIMER_0_S00_AXI_BASEADDR
static XScuGic IntcInstance;
int *timer;

void timerISR();

volatile u32   sysTickCount = 0;

static ReadyQueue ready_queues[MAX_TASK_PRIORITY];
static TCB* current_task = NULL;


int initScheduler(scheduler *scheduler,void *callback(void *),void *callBackParameter){
	int Status;
	static XScuGic_Config *GicConfig;
	GicConfig = XScuGic_LookupConfig(XPAR_PS7_SCUGIC_0_DEVICE_ID);
	Status = XScuGic_CfgInitialize(&IntcInstance, GicConfig, GicConfig->CpuBaseAddress);
	if (Status != XST_SUCCESS) {
		print("Interrupt controller init failed\n\r");
		return XST_FAILURE;
	}
	Xil_ExceptionInit();
	Xil_ExceptionRegisterHandler(XIL_EXCEPTION_ID_IRQ_INT,(Xil_ExceptionHandler)XScuGic_InterruptHandler,&IntcInstance);
	Xil_ExceptionEnable();
	Status = XScuGic_Connect(&IntcInstance, XPAR_FABRIC_RTSTIMER_0_O_INTR_INTR,(Xil_ExceptionHandler)timerISR,(void *)scheduler);
	if (Status != XST_SUCCESS) {
		print("GIC connect failed\n\r");
		return XST_FAILURE;
	}
	XScuGic_Enable(&IntcInstance, XPAR_FABRIC_RTSTIMER_0_O_INTR_INTR);
	scheduler->callback = (void *)callback;
	scheduler->callbackParameter = (void *)callBackParameter;
	return 0;
}

void timerISR(void * schduler){
	timer = (int *)TIMERBase;
	*timer = 0; //Clear interrupt
	scheduler *s = (scheduler *)schduler;
    if (s->callback != NULL) {
        s->callback(s->callbackParameter);  // call the callback
    }
}

void loadTimer(u32 timerVal){
	timer = (int *)TIMERBase;
	*((int *)timer+1) = timerVal*100;
	*timer = 1;
}

void push_ready_queue(TCB* task) {
    if (!task)
        return;

    if (task->priority >= MAX_TASK_PRIORITY) {
        xil_printf("Invalid priority %d\n\r", task->priority);
        return;
    }

    ReadyQueue* q = &ready_queues[task->priority];

    task->next = NULL;

    if (q->tail) {
        q->tail->next = task;
    } else {
        q->head = task;
    }

    q->tail = task;
    q->length++;
}

TCB* pop_ready_queue(int priority) {
    if (priority >= MAX_TASK_PRIORITY)
        return NULL;

    ReadyQueue* q = &ready_queues[priority];

    TCB* task = q->head;

    if (!task)
        return NULL;

    q->head = task->next;
    if (!q->head)
        q->tail = NULL;

    task->next = NULL;
    q->length--;
    return task;
}

TCB* get_next_task(void)
{
    for (int p = 0; p < MAX_TASK_PRIORITY; p++)
    {
        ReadyQueue* q = &ready_queues[p];

        if (q->head != NULL)
        {
            TCB* task = q->head;
            TCB* next = task->next;

            if (next != NULL)
            {
                q->head = next;

                task->next = NULL;
                q->tail->next = task;
                q->tail = task;

                return next;
            }
            else
            {
                return task;
            }
        }
    }

    return NULL;
}

void* scheduler_tick(void *arg) {
    TCB* next = get_next_task();

    if (!next) {
        loadTimer(1000000);
        xil_printf("[INFO] No tasks available\n\r");
        return NULL;
    }

    if (current_task == NULL) {
        /* First task ever - just call it directly */
        current_task = next;
        current_task->task_state = TASK_RUNNING;
        loadTimer(1000000);
        xil_printf("[INFO] Starting first task: %s\n\r", next->taskName);

        /* Call the task directly for the first time */
        /* Subsequent switches will use context_switch */
        current_task->entry(current_task->arg);

        /* If task completes, try to schedule next */
        task_exit();
        return NULL;
    }

    if(next == current_task) {
        /* Same task continues running */
        loadTimer(1000000);
        return NULL;
    }

    if (next != current_task) {
        TCB* prev = current_task;
        current_task = next;

        if (prev->task_state != TASK_TERMINATED) {
            prev->task_state = TASK_READY;
        }
        current_task->task_state = TASK_RUNNING;

        loadTimer(1000000);
        xil_printf("[INFO] Switching from %s to %s\n\r", prev->taskName, next->taskName);

        /* Perform real context switch */
        context_switch(prev, next);
    }

    return NULL;
}

void remove_from_ready_queue(TCB* t)
{
	ReadyQueue *q = &ready_queues[t->priority];

	TCB* prev = NULL;
	TCB* curr = q->head;

	while(curr) {
		if(curr == t) {
			if(prev)
				prev->next = curr->next;
			else
				q->head = curr->next;

			if(q->tail == curr)
				q->tail = prev;

			curr->next = NULL;
			q->length--;
			return;
		}

		prev = curr;
		curr = curr->next;
	}
}

TCB* get_current_task(void) {
    return current_task;
}
