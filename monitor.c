#include "monitor.h"
#include <math.h>

#define COEF_SQRT 6.0
#define OFFSET_SQRT 5.0
#define COEF_LINEAR 2.0
#define SHIFT_LINEAR 4.0
#define OFFSET_LINEAR 50.0
#define COEF_SQR 0.25
#define SHIFT_SQR 8.0
#define OFFSET_SQR 55.0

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

ProcessState check_state(double q, const Settings* s) {
    if (q >= s->q_norm_min && q <= s->q_norm_max) {
        return STATE_NORM;
    }
    return STATE_DEVIATION;
}

int read_next(FILE* in, double* x) {
    int res = fscanf(in, "%lf", x);
    if (res == 1) return 1;
    if (res == EOF) return 0;
    return -1;
}

// Функция вывода теперь пишет и на экран (stdout) и в файл (out_file)
void report_record(FILE* out_file, int n, double x, double q, ProcessState st, int is_valid, const Settings* s) {
    if (!is_valid) {
        fprintf(stderr, "[%d] X=%.2f ОШИБКА: X < %.1f\n", n, x, s->x_min_valid);
        if (out_file) fprintf(out_file, "[%d] X=%.2f ОШИБКА: X < %.1f\n", n, x, s->x_min_valid);
        return;
    }

    if (st == STATE_NORM) {
        fprintf(stdout, "[%d] X=%.2f Q=%.2f НОРМА\n", n, x, q);
        if (out_file) fprintf(out_file, "[%d] X=%.2f Q=%.2f НОРМА\n", n, x, q);
    }
    else {
        const char* reason = (q < s->q_norm_min) ? "Q < min" : "Q > max";
        double border = (q < s->q_norm_min) ? s->q_norm_min : s->q_norm_max;

        fprintf(stdout, "[%d] X=%.2f Q=%.2f ОТКЛОНЕНИЕ (%s %.1f)\n", n, x, q, reason, border);
        if (out_file) fprintf(out_file, "[%d] X=%.2f Q=%.2f ОТКЛОНЕНИЕ (%s %.1f)\n", n, x, q, reason, border);
    }
}

// Обновление статистики
void update_stats(Statistics* stats, double q) {
    stats->count++;
    stats->sum_q += q;
    if (q < stats->min_q) stats->min_q = q;
    if (q > stats->max_q) stats->max_q = q;
}

// Вывод статистики в конце
void print_statistics(FILE* out_file, const Statistics* stats) {
    if (stats->count == 0) return;

    double average = stats->sum_q / stats->count;
    double range = stats->max_q - stats->min_q;

    printf("\n--- СТАТИСТИКА ---\n");
    printf("Обработано записей: %d\n", stats->count);
    printf("Среднее Q: %.2f\n", average);
    printf("Минимальное Q: %.2f\n", stats->min_q);
    printf("Максимальное Q: %.2f\n", stats->max_q);
    printf("Размах: %.2f\n", range);

    if (out_file) {
        fprintf(out_file, "\n--- СТАТИСТИКА ---\n");
        fprintf(out_file, "Обработано записей: %d\n", stats->count);
        fprintf(out_file, "Среднее Q: %.2f\n", average);
        fprintf(out_file, "Минимальное Q: %.2f\n", stats->min_q);
        fprintf(out_file, "Максимальное Q: %.2f\n", stats->max_q);
        fprintf(out_file, "Размах: %.2f\n", range);
    }
}
