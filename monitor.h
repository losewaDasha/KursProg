#ifndef MONITOR_H
#define MONITOR_H

#include <stdio.h>

typedef enum {
    STATE_NORM = 0,
    STATE_DEVIATION = 1
} ProcessState;

typedef struct {
    double x_min_valid;
    double q_norm_min;
    double q_norm_max;
} Settings;

// Структура для статистики
typedef struct {
    int count;
    double sum_q;
    double min_q;
    double max_q;
} Statistics;

//@brief Вычисляет показатель качества Q(X)
double compute_q(double x);

//@brief Проверяет состояние процесса по значению Q
ProcessState check_state(double q, const Settings* s);

//@brief Читает следующее число из файла.
int read_next(FILE* in, double* x);

//@brief Выводит отчет по одной записи на экран и в файл
void report_record(FILE* out_file, int n, double x, double q, ProcessState st, int is_valid, const Settings* s);

//@brief Обновляет статистику на основе нового значения Q.
void update_stats(Statistics* stats, double q);

//@brief Выводит итоговую статистику (Этап 4)
void print_statistics(FILE* out_file, const Statistics* stats);

#endif
