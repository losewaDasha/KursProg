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

typedef enum {
    RECORD_VALID = 0,
    RECORD_ODZ_ERROR
} RecordKind;

/**
 * @brief Вычисляет Q по принятой кусочной формуле.
 * @param x значение X не ниже -1
 * @return Вычисленное Q.
 */
double compute_q(double x);

/**
 * @brief Проверяет попадание Q в настроенный диапазон.
 * @param q значение показателя
 * @param s настройки границ
 * @return Норма или отклонение.
 */
ProcessState check_state(double q, Settings s);

/**
 * @brief Считывает одно конечное число из любого входного потока.
 * @param in входной поток
 * @param x выходное значение
 * @return 1 при успехе, 0 в конце потока, -1 при неверных данных, -2 при ошибке чтения.
 */
int read_next(FILE* in, double* x);

/**
 * @brief Добавляет корректное Q к накопленной статистике.
 * @param st изменяемая статистика
 * @param q новое значение
 */
void update_stats(Statistics* st, double q);

/**
 * @brief Печатает одну форматированную запись в каждый указанный поток.
 * @param out1 первый поток или NULL
 * @param out2 второй поток или NULL
 * @param format строка формата
 */
void emit(FILE* out1, FILE* out2, const char* format, ...);

/**
 * @brief Выводит результат обработки одной записи.
 * @param out1 первый поток
 * @param out2 второй поток
 * @param n номер записи
 * @param x исходное значение
 * @param q результат для корректной записи
 * @param state норма или отклонение
 * @param kind тип записи
 * @param s настройки
 */
void report_record(FILE* out1, FILE* out2, int n, double x, double q,
    ProcessState state, RecordKind kind, Settings s);

/**
 * @brief Выводит счётчики и сводку по корректным значениям Q.
 * @param out1 первый поток
 * @param out2 второй поток
 * @param st накопленная статистика
 */
void print_statistics(FILE* out1, FILE* out2, Statistics st);

/**
 * @brief Возвращает русское название состояния программы.
 * @param st состояние программы
 * @return Указатель на неизменяемую строку.
 */
const char* system_state_name(SystemState st);

#endif
