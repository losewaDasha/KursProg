#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <math.h>
#include "monitor.h"

// --- ФУНКЦИЯ РАСЧЕТА Q(X) ---
double compute_q(double x) {
    if (x < 0.0) {
        return COEF_SQRT * sqrt(x + 1.0) + OFFSET_SQRT;
    }
    else if (x >= 0.0 && x <= 8.0) {
        return COEF_LINEAR * (x - SHIFT_LINEAR) + OFFSET_LINEAR;
    }
    else {
        return COEF_SQR * pow(x - SHIFT_SQR, 2.0) + OFFSET_SQR;
    }
}

// --- ФУНКЦИЯ КОНТРОЛЯ СОСТОЯНИЯ ---
int check_state(double q) {
    if (q >= Q_NORM_MIN && q <= Q_NORM_MAX) {
        return 0;
    }
    return 1;
}

// --- НОВАЯ ФУНКЦИЯ ЧТЕНИЯ ---
int read_value(FILE* f, double* x) {
    int res = fscanf(f, "%lf", x);
    if (res == 1) return 1;   // Успешно прочитали число
    if (res == EOF) return 0; // Достигнут конец файла
    return -1;                // Ошибка (например, буквы вместо цифр)
}