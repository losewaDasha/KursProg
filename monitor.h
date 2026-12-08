#ifndef MONITOR_H
#define MONITOR_H

// Границы входного параметра X
#define X_MIN 0.0
#define X_MAX 30.0
#define X_MIN_VALID -1.0

// Границы нормы для Q
#define Q_NORM_MIN 42.0
#define Q_NORM_MAX 58.0

// Коэффициенты формулы
#define COEF_SQRT 6.0
#define OFFSET_SQRT 5.0
#define COEF_LINEAR 2.0
#define SHIFT_LINEAR 4.0
#define OFFSET_LINEAR 50.0
#define COEF_SQR 0.25
#define SHIFT_SQR 8.0
#define OFFSET_SQR 55.0

// Прототипы функций
int read_value(FILE* f, double* x);
double compute_q(double x);
int check_state(double q);
int read_value(FILE* f, double* x);

#endif
