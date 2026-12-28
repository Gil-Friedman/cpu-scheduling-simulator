#include <stdlib.h>
#include "process.h"
#include "scheduler.h"

scheduler_t *scheduler_create(pcb_t *processes,
                              int process_count,
                              algorithm_t alg,
                              int quantum)
{
    // Basic parameter checks
    if (processes == NULL || process_count <= 0) {
        return NULL;
    }

    // For Round Robin, quantum must be positive
    if (alg == ALG_RR && quantum <= 0) {
        return NULL;
    }

    if (alg != ALG_RR && alg != ALG_FCFS) return NULL;
    for (int i = 0; i < process_count; ++i) {
        const pcb_t *p = &processes[i];
        if (p->pid < 0 || p->arrival_time < 0 || p->cpu_burst <= 0) return NULL;
        if (p->is_io_bound && (p->io_duration <= 0 || p->io_frequency <= 0))
            return NULL;
        for (int j = 0; j < i; ++j)
            if (p->pid == processes[j].pid) return NULL;
    }

    // Allocate scheduler object
    scheduler_t *sched = malloc(sizeof(*sched));
    if (sched == NULL) {
        return NULL;    // memory allocation failed
    }

    sched->ready = calloc((size_t)process_count, sizeof(*sched->ready));
    if (!sched->ready) {
        free(sched);
        return NULL;
    }
    sched->front = sched->count = 0;
    sched->expired = NULL;
    sched->last_pid = -1;

    sched->table         = processes;
    sched->process_count = process_count;
    sched->time          = 0;
    sched->quantum       = (alg == ALG_RR) ? quantum : 0;
    sched->alg           = alg;
    sched->running       = NULL;
    sched->time_in_quantum = 0;
    sched->busy_time     = 0;

    // Initialize all PCBs to a clean starting state
    for (int i = 0; i < process_count; i++) {
        pcb_t *p = &sched->table[i];

        p->remaining_time = p->cpu_burst;

        p->io_counter   = 0;
        p->io_remaining = 0;

        p->state = STATE_NEW;

        p->first_run_time  = -1;
        p->completion_time = -1;
        p->waiting_time    = 0;
    }

    return sched;
}

/* A process can occupy at most one queue slot. */
static void enqueue(scheduler_t *s, pcb_t *p) {
    int tail = (s->front + s->count) % s->process_count;
    s->ready[tail] = p;
    p->state = STATE_READY;
    ++s->count;
}

static void dispatch(scheduler_t *s) {
    if (s->running || !s->count) return;
    pcb_t *p = s->ready[s->front];
    s->front = (s->front + 1) % s->process_count;
    --s->count;
    s->running = p;
    p->state = STATE_RUNNING;
    if (p->first_run_time < 0) p->first_run_time = s->time;
    s->time_in_quantum = 0;
}

void scheduler_step(scheduler_t *s) {
    if (!s || scheduler_all_finished(s)) return;
    /* Admit arrivals and I/O completions in input order, then the job
       whose slice expired at this boundary. Previously queued jobs stay first. */
    for (int i = 0; i < s->process_count; ++i) {
        pcb_t *p = &s->table[i];
        if ((p->state == STATE_NEW && p->arrival_time == s->time) ||
            (p->state == STATE_BLOCKED && p->io_remaining == 0))
            enqueue(s, p);
    }
    if (s->expired) {
        enqueue(s, s->expired);
        s->expired = NULL;
    }
    dispatch(s);
    for (int i = 0; i < s->process_count; ++i) {
        pcb_t *p = &s->table[i];
        if (p->state == STATE_READY) ++p->waiting_time;
        if (p->state == STATE_BLOCKED) --p->io_remaining;
    }

    pcb_t *p = s->running;
    s->last_pid = p ? p->pid : -1;
    ++s->time;
    if (!p) return;
    ++s->busy_time;
    --p->remaining_time;
    if (p->is_io_bound) ++p->io_counter;
    if (s->alg == ALG_RR) ++s->time_in_quantum;

    /* Finishing and blocking take priority over time-slice expiration. */
    if (!p->remaining_time) {
        p->state = STATE_TERMINATED;
        p->completion_time = s->time;
    } else if (p->is_io_bound && p->io_counter == p->io_frequency) {
        p->state = STATE_BLOCKED;
        p->io_remaining = p->io_duration;
        p->io_counter = 0;
    } else if (s->alg == ALG_RR && s->time_in_quantum == s->quantum) {
        p->state = STATE_READY;
        s->expired = p;
    } else {
        return;
    }
    s->running = NULL;
    s->time_in_quantum = 0;
}

int scheduler_all_finished(scheduler_t *sched) {
    if (sched == NULL) {
        return 1;
    }

    for (int i = 0; i < sched->process_count; i++) {
        pcb_t *p = &sched->table[i];
        if (p->state != STATE_TERMINATED) {
            return 0;
        }
    }
    return 1;
}

void scheduler_get_metrics(scheduler_t *sched,
                           double *avg_wait,
                           double *avg_turnaround,
                           double *avg_response,
                           double *cpu_util,
                           double *throughput,
                           double *fairness)
{
    if (!sched || !scheduler_all_finished(sched)) return;
    int n = sched->process_count;
    double sum_wait = 0.0;
    double sum_turn = 0.0;
    double sum_resp = 0.0;

    int min_wait = sched->table[0].waiting_time;
    int max_wait = min_wait;

    for (int i = 0; i < n; i++) {
        pcb_t *p = &sched->table[i];

        int wait = p->waiting_time;
        int turn = p->completion_time - p->arrival_time;
        int resp = p->first_run_time - p->arrival_time;

        sum_wait += wait;
        sum_turn += turn;
        sum_resp += resp;

        if (wait < min_wait) min_wait = wait;
        if (wait > max_wait) max_wait = wait;
    }

    if (avg_wait) {
        *avg_wait = sum_wait / n;
    }
    if (avg_turnaround) {
        *avg_turnaround = sum_turn / n;
    }
    if (avg_response) {
        *avg_response = sum_resp / n;
    }

    if (cpu_util) *cpu_util = (double)sched->busy_time / sched->time;
    if (throughput) *throughput = (double)n / sched->time;
    if (fairness) *fairness = (double)(max_wait - min_wait);
}

void scheduler_destroy(scheduler_t *sched) {
    if (sched == NULL) {
        return;
    }
    free(sched->ready);
    free(sched);
}

