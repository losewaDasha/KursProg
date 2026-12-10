#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <locale.h>
#include <string.h>
#include "monitor.h" 

// Объявляем функцию обработки файла
void process_file(const char* filename);

int main(void) {
    setlocale(LC_ALL, "Russian");

    printf("Добро пожаловать в систему мониторинга содержания примесей!\n");
    printf("Программа рассчитывает показатель качества Q(X) и контролирует состояние процесса.\n\n");

    char filename[256];

    printf("Введите имя файла с данными: ");
    if (scanf("%255s", filename) != 1) {
        printf("Ошибка чтения имени файла.\n");
        return 1;
    }

    process_file(filename);

    return 0;
}

void process_file(const char* filename) {
    // Преподаватель просил перенести объявления в начало функции (до fopen)
    double x;
    int record_count = 0;
    int read_status;
    FILE* file;

    file = fopen(filename, "r");

    if (file == NULL) {
        printf("Ошибка: Не удалось открыть файл '%s'. Проверьте, существует ли он.\n", filename);
        return;
    }

    printf("\n--- Начало потоковой обработки файла: %s ---\n", filename);

    // Используем новую функцию read_value для потокового чтения
    while ((read_status = read_value(file, &x)) == 1) {
        record_count++;

        // Проверка ОДЗ
        if (x < X_MIN_VALID) {
            printf("[Запись %d] Ошибка: X = %.2f выходит за ОДЗ (X >= %.1f). Пропуск.\n", record_count, x, X_MIN_VALID);
            continue;
        }

        // Расчет и контроль
        double q = compute_q(x);
        int state = check_state(q);

        // Вывод
        printf("[Запись %d] X: %5.2f %% | Q: %6.2f | ", record_count, x, q);
        if (state == 0) {
            printf("Состояние: НОРМА\n");
        }
        else {
            printf("Состояние: ОТКЛОНЕНИЕ\n");
        }
    }

    // Проверка, если цикл прервался из-за ошибки формата (-1)
    if (read_status == -1) {
        printf("Внимание: Обнаружены некорректные данные в файле (не числа).\n");
    }

    if (record_count == 0) {
        printf("Файл пуст или не содержит корректных числовых данных.\n");
    }
    else {
        printf("\n--- Обработка завершена. Всего записей: %d ---\n", record_count);
    }

    fclose(file);
}