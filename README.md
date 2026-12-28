# CPU scheduling simulator

A discrete-time C library comparing first-come, first-served (FCFS) with Round Robin (RR) on a single simulated CPU. The model tracks arrival, waiting, execution, I/O blocking and completion for every process.

## Try the same three jobs under both policies

```sh
make demo
make test
```

The [demo](src/demo.c) starts a five-tick CPU job and a three-tick job that blocks for two ticks after each CPU tick. A third job arrives at tick 2 and needs two ticks. Each trace entry is the running PID. A dash marks an idle tick.

| Policy | CPU trace | Mean first response | Utilization | Completion time |
| --- | --- | ---: | ---: | ---: |
| FCFS | `1 1 1 1 1 2 3 3 2 - - 2` | 3.00 ticks | 83.3% | 12 ticks |
| RR, quantum 2 | `1 1 2 3 3 1 1 2 1 - 2` | 1.00 tick | 90.9% | 11 ticks |

In this workload, RR lets process 2 start its first I/O operation earlier. More of its blocked time overlaps other CPU work. Both policies still average 3 ticks of ready-queue waiting time. The result depends on the workload and the quantum.

## Queue semantics

1. Keep existing ready jobs in FIFO order. Append arrivals and I/O completions at the current boundary in input order.
2. Append a job whose quantum just expired. Dispatch the queue head if the CPU is free.
3. Charge waiting time to ready jobs and advance outstanding I/O by one tick.
4. Execute one CPU tick. Completion takes precedence over blocking, which takes precedence over quantum expiration.

A full I/O duration of two ticks leaves the process unavailable for the next two ticks. A circular queue provides constant-time enqueue and dispatch. Each step scans the process table for arrivals and accounting in O(n) time. The simulation uses O(n) memory.

## Use the library

`make` builds `build/libscheduler.a` and the example executable. The project requires a C11 compiler, Make and ar. See [scheduler.h](include/scheduler.h) and [process.h](include/process.h) for the interface.

```c
pcb_t jobs[] = {{.pid=1, .cpu_burst=3}, {.pid=2, .cpu_burst=3}};
scheduler_t *s = scheduler_create(jobs, 2, ALG_RR, 1);
if (!s) return 1;
while (!scheduler_all_finished(s)) {
    scheduler_step(s);
    printf("%d ", s->last_pid);
}
scheduler_destroy(s);
/* 1 2 1 2 1 2 */
```

The caller owns the job array. CPU bursts represent total CPU demand. I/O frequency counts executed CPU ticks. Choose positive burst lengths, unique nonnegative PIDs and times that fit in a signed int. There is no context-switch overhead. Blocked processes perform I/O independently.

After completion, `scheduler_get_metrics` reports mean waiting time, turnaround and response time, CPU utilization, throughput and the difference between maximum and minimum waiting times. Pass NULL for outputs you do not need.

## Regression tests and origin

[The tests](tests/test.c) distinguish RR rotation from repeatedly selecting the lowest PID. They also cover simultaneous arrivals and expired slices, idle periods, I/O timing, all six metrics and invalid inputs.

Based on operating systems coursework at Ben-Gurion University of the Negev. This portfolio edition reconstructs the missing process header, replaces PID-based selection with a FIFO ready queue and adds the demo, build and tests. The traces above describe this edition.
