#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <locale.h>
#include <windows.h>
#include <string.h>
#include "monitor.h"

int main(void) {
    setlocale(LC_ALL, "Russian");
    
    Settings settings = { -1.0, 42.0, 58.0 }; // Значения по умолчанию
    char filename[256] = "";
    int choice;

    while (1) {
        // Главное меню
        printf("\n--- МЕНЮ ---\n");
        printf("1) Указать файл данных (сейчас: %s)\n", filename[0] ? filename : "не выбран");
        printf("2) Задать границы нормы Q (сейчас: %.1f - %.1f)\n", settings.q_norm_min, settings.q_norm_max);
        printf("3) Выбрать источник: файл / stdin\n");
        printf("4) Запустить обработку\n");
        printf("0) Выход\n");
        printf("Выбор: ");

        // Чтение и защита от неверного ввода
        if (scanf("%d", &choice) != 1) {
            printf("Ошибка ввода! Введите номер пункта.\n");
            while (getchar() != '\n'); // Очистка буфера
            continue;
        }
        while (getchar() != '\n'); // Очистка буфера после числа

        if (choice == 0) break;

        if (choice == 1) {
            printf("Введите имя файла: ");
            if (scanf("%255s", filename) != 1) {
                printf("Ошибка ввода имени файла.\n");
                while (getchar() != '\n');
            }
        }
        else if (choice == 2) {
            printf("Введите новые границы Q (min max): ");
            if (scanf("%lf %lf", &settings.q_norm_min, &settings.q_norm_max) != 2) {
                printf("Ошибка! Введите два числа через пробел.\n");
                settings.q_norm_min = 42.0;
                settings.q_norm_max = 58.0;
                while (getchar() != '\n');
            }
        }
        else if (choice == 3) {
            printf("Введите '-' для чтения из stdin или имя файла: ");
            if (scanf("%255s", filename) != 1) {
                printf("Ошибка ввода.\n");
                while (getchar() != '\n');
            }
        }
        else if (choice == 4) {
            if (strlen(filename) == 0) {
                fprintf(stderr, "Ошибка: Файл не выбран!\n");
                continue;
            }

            FILE* file = NULL;
            int is_stdin = (strcmp(filename, "-") == 0);

            if (is_stdin) {
                file = stdin;
                printf("--- Чтение из стандартного потока ввода (введите числа, Ctrl+D / Ctrl+Z для завершения) ---\n");
            }
            else {
                file = fopen(filename, "r");
                if (file == NULL) {
                    fprintf(stderr, "Ошибка: Не удалось открыть файл '%s'.\n", filename);
                    continue;
                }
            }

            printf("\n--- Начало обработки ---\n");
            int record_count = 0;
            double x;
            int read_status;

            while ((read_status = read_next(file, &x)) == 1) {
                record_count++;

                if (x < settings.x_min_valid) {
                    report_record(record_count, x, 0, 0, 0, &settings);
                    continue;
                }

                double q = compute_q(x);
                ProcessState state = check_state(q, &settings);

                report_record(record_count, x, q, state, 1, &settings);
            }

            if (read_status == -1) {
                fprintf(stderr, "\nВнимание: Обнаружены некорректные данные в файле (не числа).\n");
            }

            if (record_count == 0) {
                fprintf(stderr, "\nФайл пуст или не содержит корректных данных.\n");
            }
            else {
                fprintf(stderr, "\n--- Обработка завершена. Всего записей: %d ---\n", record_count);
            }

            if (!is_stdin) {
                fclose(file);
            }
        }
        else {
            fprintf(stderr, "Неверный пункт меню.\n");
        }
    }

    return 0;
}
