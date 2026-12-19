#ifndef MONITOR_H
#define MONITOR_H

/* Разрешаем стандартные функции C в Visual Studio. */
#if defined(_MSC_VER) && !defined(_CRT_SECURE_NO_WARNINGS)
#define _CRT_SECURE_NO_WARNINGS
#endif

#include <stdio.h>

typedef struct {
    double x_min, q_min, q_max;
    int detailed;
} Settings;

typedef struct {
    int count, errors, deviations;
    double sum, min, max;
} Statistics;

typedef enum { READ_OK, READ_END, READ_BAD, READ_ERROR, READ_TOO_LARGE } ReadResult;

/** Проверяет остаток строки меню и читает её до конца. */
int finish_line(void);
/** Вычисляет Q для X >= -1. */
double compute_q(double x);
/** Читает очередное X из in и возвращает результат чтения. */
ReadResult read_next(FILE *in, double *x);
/** Печатает одну запись в out и возвращает 1 при отклонении Q. */
int print_record(FILE *out, int number, double x, double q, Settings s);
/** Добавляет Q и признак отклонения к статистике st. */
void add_result(Statistics *st, double q, int deviation);
/** Печатает сводку и итоговое состояние в out. */
void print_summary(FILE *out, Statistics st, ReadResult result);
/** Запускает обработку источника path с настройками s. */
void run_monitor(const char *path, Settings s);

#endif
