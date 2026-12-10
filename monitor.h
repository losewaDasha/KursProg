#ifndef MONITOR_H
#define MONITOR_H

#include <stdio.h>

// Замечание 4: Использование enum вместо магических чисел 0/1
typedef enum {
    STATE_NORM = 0,
    STATE_DEVIATION = 1
} ProcessState;

// Замечание 5: Передача настроек структурой по указателю
typedef struct {
    double x_min_valid;
    double q_norm_min;
    double q_norm_max;
} Settings;

/**
 * @brief Вычисляет показатель качества Q(X).
 * @param x Значение параметра X.
 * @return Значение Q(X).
 */
double compute_q(double x);

/**
 * @brief Проверяет состояние процесса по значению Q.
 * @param q Значение показателя качества.
 * @param s Указатель на структуру с настройками границ нормы.
 * @return Состояние STATE_NORM или STATE_DEVIATION.
 */
ProcessState check_state(double q, const Settings* s);

/**
 * @brief Читает следующее число из файла.
 * @param in Указатель на открытый файл.
 * @param x Указатель для сохранения прочитанного значения.
 * @return 1 - успешно, 0 - конец файла (EOF), -1 - ошибка формата.
 */
int read_next(FILE* in, double* x);

/**
 * @brief Выводит отчет по одной записи.
 * @param n Номер записи.
 * @param x Значение X.
 * @param q Вычисленное значение Q (если X валиден).
 * @param st Состояние процесса.
 * @param is_valid Флаг валидности X (0 - ошибка ОДЗ, 1 - ок).
 * @param s Указатель на настройки (для вывода причины отклонения).
 */
void report_record(int n, double x, double q, ProcessState st, int is_valid, const Settings* s);

#endif // MONITOR_H
