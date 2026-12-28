#include <stdio.h>
#include "scheduler.h"

static int run(algorithm_t policy, int quantum) {
    pcb_t tasks[] = {
        {.pid=1, .cpu_burst=5},
        {.pid=2, .cpu_burst=3, .is_io_bound=1, .io_frequency=1, .io_duration=2},
        {.pid=3, .cpu_burst=2, .arrival_time=2}
    };
    scheduler_t *s = scheduler_create(tasks, 3, policy, quantum);
    if (!s) return 1;
    printf("%-9s", policy == ALG_FCFS ? "FCFS" : "RR (q=2)");
    while (!scheduler_all_finished(s)) {
        scheduler_step(s);
        if (s->last_pid < 0) printf(" -");
        else printf(" %d", s->last_pid);
    }
    double w,t,r,u,p,f;
    scheduler_get_metrics(s,&w,&t,&r,&u,&p,&f);
    printf("\n  wait %.2f | turnaround %.2f | response %.2f | CPU %.1f%% | jobs/tick %.3f | wait gap %.0f\n",
           w,t,r,u*100,p,f);
    scheduler_destroy(s);
    return 0;
}

int main(void) {
    puts("CPU trace (one PID per tick, - means idle)");
    return run(ALG_FCFS, 0) || run(ALG_RR, 2);
}
