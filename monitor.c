#define _CRT_SECURE_NO_WARNINGS
#include "monitor.h"
#include <math.h>
#include <float.h>
#include <stdarg.h>

#define COEF_SQRT     6.0
#define OFFSET_SQRT   5.0
#define COEF_LINEAR   2.0
#define SHIFT_LINEAR  4.0
#define OFFSET_LINEAR 50.0
#define COEF_SQR      0.25
#define SHIFT_SQR     8.0
#define OFFSET_SQR    55.0

/**
 * @brief Вычисляет Q по принятой кусочной формуле.
 * @param x значение X не ниже -1
 * @return Вычисленное Q.
 */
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

/**
 * @brief Проверяет попадание Q в настроенный диапазон.
 * @param q значение показателя
 * @param s настройки границ
 * @return Норма или отклонение.
 */
ProcessState check_state(double q, Settings s) {
    if (q >= s.q_norm_min && q <= s.q_norm_max) {
        return STATE_NORM;
    }
    return STATE_DEVIATION;
}

/**
 * @brief Считывает одно конечное число из любого входного потока.
 * @param in входной поток
 * @param x выходное значение
 * @return 1 при успехе, 0 в конце потока, -1 при неверных данных, -2 при ошибке чтения.
 */
int read_next(FILE* in, double* x) {
    int result = fscanf(in, "%lf", x);
    if (result == EOF) return ferror(in) ? -2 : 0;
    if (result != 1 || !(*x >= -DBL_MAX && *x <= DBL_MAX)) return -1;

    /* Проверка разделителя не допускает обработку числового префикса, например 7abc. */
    char separator[2];
    int boundary = fscanf(in, "%1[ \t\r\n\v\f]", separator);
    if (boundary == EOF && ferror(in)) return -2;
    return boundary == 0 ? -1 : 1;
}

/**
 * @brief Добавляет корректное Q к накопленной статистике.
 * @param st изменяемая статистика
 * @param q новое значение
 */
void update_stats(Statistics* st, double q) {
    st->count++;
    st->sum_q += q;
    if (st->count == 1 || q < st->min_q) st->min_q = q;
    if (st->count == 1 || q > st->max_q) st->max_q = q;
}

/**
 * @brief Печатает одну форматированную запись в каждый указанный поток.
 * @param out1 первый поток или NULL
 * @param out2 второй поток или NULL
 * @param format строка формата
 */
void emit(FILE* out1, FILE* out2, const char* format, ...) {
    va_list args;
    va_start(args, format);
    if (out1) {
        va_list first;
        va_copy(first, args);
        vfprintf(out1, format, first);
        va_end(first);
    }
    if (out2 && out2 != out1) vfprintf(out2, format, args);
    va_end(args);
}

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
    ProcessState state, RecordKind kind, Settings s) {
    if (kind == RECORD_ODZ_ERROR) {
        emit(out1, out2, "[%d] X=%.2f ОШИБКА: X < %.1f\n", n, x, s.x_min_valid);
        return;
    }

    if (state == STATE_NORM) {
        emit(out1, out2, "[%d] X=%.2f Q=%.2f НОРМА\n", n, x, q);
        return;
    }

    if (s.mode == OUTPUT_FULL) {
        if (q < s.q_norm_min) {
            emit(out1, out2, "[%d] X=%.2f Q=%.2f ОТКЛОНЕНИЕ (Q < %.1f)\n",
                n, x, q, s.q_norm_min);
        }
        else {
            emit(out1, out2, "[%d] X=%.2f Q=%.2f ОТКЛОНЕНИЕ (Q > %.1f)\n",
                n, x, q, s.q_norm_max);
        }
    }
    else {
        emit(out1, out2, "[%d] X=%.2f Q=%.2f ОТКЛОНЕНИЕ\n", n, x, q);
    }
}

/**
 * @brief Выводит счётчики и сводку по корректным значениям Q.
 * @param out1 первый поток
 * @param out2 второй поток
 * @param st накопленная статистика
 */
void print_statistics(FILE* out1, FILE* out2, Statistics st) {
    if (st.count == 0) {
        emit(out1, out2, "\nНет корректных данных для расчёта статистики.\n");
        return;
    }

    double average = st.sum_q / st.count;
    double range = st.max_q - st.min_q;

    emit(out1, out2, "\n--- СТАТИСТИКА ---\n");
    emit(out1, out2, "Обработано корректных записей: %d\n", st.count);
    emit(out1, out2, "Ошибок ОДЗ: %d\n", st.error_count);
    emit(out1, out2, "Отклонений: %d\n", st.deviation_count);
    emit(out1, out2, "Среднее Q: %.2f\n", average);
    emit(out1, out2, "Минимальное Q: %.2f\n", st.min_q);
    emit(out1, out2, "Максимальное Q: %.2f\n", st.max_q);
    emit(out1, out2, "Размах: %.2f\n", range);
}

/**
 * @brief Возвращает русское название состояния программы.
 * @param st состояние программы
 * @return Указатель на неизменяемую строку.
 */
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
