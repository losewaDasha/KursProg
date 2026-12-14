#ifndef MONITOR_H
#define MONITOR_H

#include <stdio.h>

typedef enum {
    STATE_NORM = 0,
    STATE_DEVIATION = 1
} ProcessState;

typedef enum {
    SYS_INIT = 0,
    SYS_WORK,
    SYS_NORM,
    SYS_WARNING,
    SYS_ALARM,
    SYS_END
} SystemState;

typedef enum {
    OUTPUT_SHORT = 0,
    OUTPUT_FULL = 1
} OutputMode;

typedef struct {
    double x_min_valid;
    double q_norm_min;
    double q_norm_max;
    OutputMode mode;
} Settings;

typedef struct {
    int count;
    int error_count;
    int deviation_count;
    double sum_q;
    double min_q;
    double max_q;
} Statistics;

double compute_q(double x);
ProcessState check_state(double q, Settings s);
int read_next(FILE* in, double* x, int is_stdin);
void update_stats(Statistics* st, double q);
void report_record(FILE* out, int n, double x, double q,
    ProcessState state, int is_valid, Settings s);
void print_statistics(FILE* out, Statistics st);
const char* system_state_name(SystemState st);

#endif
