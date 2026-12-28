#include "scheduler.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#define CHECK(e) do { if (!(e)) { fprintf(stderr, "line %d: %s\n", __LINE__, #e); exit(1); } } while (0)

static void trace(scheduler_t *s, const char *expected) {
    CHECK(s);
    while (*expected) {
        CHECK(!scheduler_all_finished(s));
        scheduler_step(s);
        int pid = *expected == '-' ? -1 : *expected - '0';
        CHECK(s->last_pid == pid);
        ++expected;
    }
    CHECK(scheduler_all_finished(s));
    int end = s->time;
    scheduler_step(s);
    CHECK(s->time == end);
}

int main(void) {
    pcb_t jobs[] = {{.pid=1, .cpu_burst=3}, {.pid=2, .cpu_burst=3}};
    CHECK(!scheduler_create(NULL,2,ALG_FCFS,1));
    CHECK(!scheduler_create(jobs,2,ALG_RR,0));
    CHECK(!scheduler_create(jobs,0,ALG_RR,1));
    scheduler_t *s = scheduler_create(jobs,2,ALG_RR,1);
    double w=-1,t,r,u,p,g;
    CHECK(s);
    scheduler_get_metrics(s,&w,NULL,NULL,NULL,NULL,NULL);
    CHECK(w == -1);
    trace(s,"121212");
    scheduler_get_metrics(s,&w,&t,&r,&u,&p,&g);
    CHECK(w == 2.5 && t == 5.5 && r == 0.5);
    CHECK(u == 1 && fabs(p-1.0/3) < 1e-9 && g == 1);
    scheduler_destroy(s);
    s = scheduler_create(jobs,2,ALG_FCFS,0);
    trace(s,"111222");
    scheduler_destroy(s);
    jobs[1].arrival_time = 2;
    s = scheduler_create(jobs,2,ALG_RR,2);
    trace(s,"112212");
    scheduler_destroy(s);
    pcb_t io[] = {{.pid=8,.arrival_time=1,.cpu_burst=3,.is_io_bound=1,
                   .io_frequency=1,.io_duration=2}, {.pid=3,.arrival_time=1,.cpu_burst=2}};
    s = scheduler_create(io,1,ALG_RR,1);
    trace(s,"-8--8--8");
    CHECK(s->busy_time==3 && io[0].waiting_time==0);
    scheduler_destroy(s);
    s = scheduler_create(io,2,ALG_FCFS,0);
    trace(s,"-8338--8");
    scheduler_destroy(s);
    io[0].io_duration=0;
    CHECK(!scheduler_create(io,2,ALG_RR,3));
    jobs[1].pid=1;
    CHECK(!scheduler_create(jobs,2,ALG_FCFS,1));
    puts("PASS  FIFO order, RR rotation, arrival ties, I/O, idle ticks, metrics and invalid inputs");
}
