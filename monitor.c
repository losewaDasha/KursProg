#define _CRT_SECURE_NO_WARNINGS
#include "monitor.h"
#include <math.h>
#include <string.h>
#include <stdlib.h>

#define COEF_SQRT     6.0
#define OFFSET_SQRT   5.0
#define COEF_LINEAR   2.0
#define SHIFT_LINEAR  4.0
#define OFFSET_LINEAR 50.0
#define COEF_SQR      0.25
#define SHIFT_SQR     8.0
#define OFFSET_SQR    55.0

double compute_q(double x) {
    if (x < 0.0) {
        return COEF_SQRT * sqrt(x + 1.0) + OFFSET_SQRT;
    }
    else if (x >= 0.0 && x <= 8.0) {
        return COEF_LINEAR * (x - SHIFT_LINEAR) + OFFSET_LINEAR;
    }
    else {
        return COEF_SQR * (x - SHIFT_SQR) * (x - SHIFT_SQR) + OFFSET_SQR;
    }
}

ProcessState check_state(double q, Settings s) {
    if (q >= s.q_norm_min && q <= s.q_norm_max) {
        return STATE_NORM;
    }
    return STATE_DEVIATION;
}

int read_next(FILE* in, double* x, int is_stdin) {
    if (is_stdin) {
        char line[256];
        while (fgets(line, sizeof(line), in) != NULL) {
            char* p = line;
            while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') p++;

            if (*p == '\0') continue;

            if (strncmp(p, "end", 3) == 0 ||
                strncmp(p, "exit", 4) == 0 ||
                strncmp(p, "q", 1) == 0) {
                return 0;
            }

            if (sscanf(p, "%lf", x) == 1) {
                return 1;
            }
            return -1;
        }
        return 0;
    }

    char token[64];
    int res = fscanf(in, "%63s", token);
    if (res != 1) {
        return (res == EOF) ? 0 : -1;
    }

    for (char* c = token; *c; ++c) {
        if (*c == ',') *c = '.';
    }

    char* endptr = NULL;
    double val = strtod(token, &endptr);
    if (endptr == token || *endptr != '\0') {
        return -1;
    }

    *x = val;
    return 1;
}

void update_stats(Statistics* st, double q) {
    st->count++;
    st->sum_q += q;
    if (q < st->min_q) st->min_q = q;
    if (q > st->max_q) st->max_q = q;
}

void report_record(FILE* out, int n, double x, double q,
    ProcessState state, int is_valid, Settings s) {
    if (!out) return;

    if (!is_valid) {
        fprintf(out, "[%d] X=%.2f ОШИБКА: X < %.1f\n", n, x, s.x_min_valid);
        return;
    }

    if (state == STATE_NORM) {
        fprintf(out, "[%d] X=%.2f Q=%.2f НОРМА\n", n, x, q);
        return;
    }

    if (s.mode == OUTPUT_FULL) {
        if (q < s.q_norm_min) {
            fprintf(out, "[%d] X=%.2f Q=%.2f ОТКЛОНЕНИЕ (Q < %.1f)\n",
                n, x, q, s.q_norm_min);
        }
        else {
            fprintf(out, "[%d] X=%.2f Q=%.2f ОТКЛОНЕНИЕ (Q > %.1f)\n",
                n, x, q, s.q_norm_max);
        }
    }
    else {
        fprintf(out, "[%d] X=%.2f Q=%.2f ОТКЛОНЕНИЕ\n", n, x, q);
    }
}

void print_statistics(FILE* out, Statistics st) {
    if (!out || st.count == 0) {
        if (out) fprintf(out, "\nНет корректных данных для расчёта статистики.\n");
        return;
    }

    double average = st.sum_q / st.count;
    double range = st.max_q - st.min_q;

    fprintf(out, "\n--- СТАТИСТИКА ---\n");
    fprintf(out, "Обработано корректных записей: %d\n", st.count);
    fprintf(out, "Ошибок ОДЗ: %d\n", st.error_count);
    fprintf(out, "Отклонений: %d\n", st.deviation_count);
    fprintf(out, "Среднее Q: %.2f\n", average);
    fprintf(out, "Минимальное Q: %.2f\n", st.min_q);
    fprintf(out, "Максимальное Q: %.2f\n", st.max_q);
    fprintf(out, "Размах: %.2f\n", range);
}

const char* system_state_name(SystemState st) {
    switch (st) {
    case SYS_INIT:    return "ИНИЦИАЛИЗАЦИЯ";
    case SYS_WORK:    return "РАБОТА";
    case SYS_NORM:    return "НОРМА";
    case SYS_WARNING: return "ПРЕДУПРЕЖДЕНИЕ";
    case SYS_ALARM:   return "ТРЕВОГА";
    case SYS_END:     return "КОНЕЦ";
    default:          return "НЕИЗВЕСТНО";
    }
}
