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
        // Замечание 9: Убрали pow, используем умножение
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
    if (res == 1) return 1;  // Успешно прочитали
    if (res == EOF) return 0; // Конец файла
    return -1;               // Ошибка формата
}

void report_record(int n, double x, double q, ProcessState st, int is_valid, const Settings* s) {
    if (!is_valid) {
        // Ошибки ОДЗ выводим в stderr
        fprintf(stderr, "[%d] X=%.2f ОШИБКА: X < %.1f\n", n, x, s->x_min_valid);
        return;
    }

    // Таблицу результатов выводим в stdout
    fprintf(stdout, "[%d] X=%.2f Q=%.2f ", n, x, q);

    if (st == STATE_NORM) {
        fprintf(stdout, "НОРМА\n");
    }
    else {
        // Замечание 7: Поясняем причину отклонения
        if (q < s->q_norm_min) {
            fprintf(stdout, "ОТКЛОНЕНИЕ (Q < %.1f)\n", s->q_norm_min);
        }
        else {
            fprintf(stdout, "ОТКЛОНЕНИЕ (Q > %.1f)\n", s->q_norm_max);
        }
    }
}