#include <stdio.h>
#include "scheduler.h"
#include "task.h"
#include "xil_printf.h"

int count = 0;

void task1(void *arg) {
	for(int i = 0; i < 100; i++) {
		xil_printf("Task 1 is running: %d\n\r", i);
		task_yield();
	}
	xil_printf("Task 1 completed!\n\r");
}

void task2(void *arg) {
	for(int i = 0; i < 100; i++) {
		xil_printf("Task 2 is running: %d\n\r", i);
		task_yield();
	}
	xil_printf("Task 2 completed!\n\r");
}

void task3(void *arg) {
	for(int i = 0; i < 100; i++) {
		xil_printf("Task 3 is running: %d\n\r", i);
		task_yield();
	}
	xil_printf("Task 3 completed!\n\r");
}


scheduler myscheduler;

int main(){
	xil_printf("Initializing RTOS...\n\r");

	// Initialize task system
	task_init_system();

	// Create tasks
	task_create(task1, "Task 1", NULL, 1);
	task_create(task2, "Task 2", NULL, 2);
	task_create(task3, "Task 3", NULL, 3);

	xil_printf("Tasks created\n\r");

	// Initialize scheduler with callback
	initScheduler(&myscheduler, scheduler_tick, NULL);

	xil_printf("Scheduler initialized\n\r");

	// Load timer and start scheduling
	loadTimer(1000000);

	xil_printf("Timer started - waiting for first interrupt...\n\r");

	// Main loop - scheduler runs via timer interrupts
	while(1) {
		// Idle loop - tasks run via timer ISR calling scheduler_tick
		// You could put the processor in low-power mode here
	}

	return 0;
}
