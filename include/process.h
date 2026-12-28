#ifndef PROCESS_H
#define PROCESS_H

typedef enum {
    STATE_NEW, STATE_READY, STATE_RUNNING, STATE_BLOCKED, STATE_TERMINATED
} process_state_t;

typedef struct {
    /* Workload. All times are integer ticks. */
    int pid, arrival_time, cpu_burst;
    int is_io_bound, io_frequency, io_duration;

    /* Runtime state initialized by scheduler_create(). */
    process_state_t state;
    int remaining_time, io_counter, io_remaining;
    int first_run_time, completion_time, waiting_time;
} pcb_t;
#endif
