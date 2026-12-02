#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <math.h>
#include "glav2.h"

void process_file(const char* filename) {
    FILE* file = fopen(filename, "r");

    if (file == NULL) {
        printf("Ошибка: Не удалось открыть файл '%s'. Проверьте, существует ли он.\n", filename);
        return;
    }

    double x;
    int record_count = 0;

    printf("\n--- Начало потоковой обработки файла: %s ---\n", filename);

    // Потоковое чтение 
    while (fscanf(file, "%lf", &x) == 1) {
        record_count++;

        // Обработка некорректной записи
        if (x < X_MIN_VALID) {
            printf("[Запись %d] Ошибка: X = %.2f выходит за допустимые пределы (X >= %.1f). Пропуск.\n", record_count, x, X_MIN_VALID);
            continue; // Переходим к следующей строке
        }

        // Расчет и контроль
        double q = compute_q(x);
        int state = check_state(q);

        // Вывод результата
        printf("[Запись %d] X: %5.2f %% | Q: %6.2f | ", record_count, x, q);
        if (state == 0) {
            printf("Состояние: НОРМА\n");
        }
        else {
            printf("Состояние: ОТКЛОНЕНИЕ\n");
        }
    }

    // Обработка пустого файла и конца файла
    if (record_count == 0) {
        printf("Файл пуст или не содержит корректных числовых данных.\n");
    }
    else {
        printf("\n--- Обработка завершена. Всего записей: %d ---\n", record_count);
    }
    fclose(file);
}

// Функция расчета Q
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

// Функция контроля
int check_state(double q) {
    if (q >= Q_NORM_MIN && q <= Q_NORM_MAX) {
        return 0;
    }
    return 1;
}
