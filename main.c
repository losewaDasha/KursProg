#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <locale.h>
#include <string.h>
#include "monitor.h"

int main(void) {
    setlocale(LC_ALL, "Russian");

    Settings settings = { -1.0, 42.0, 58.0 };
    char filename[256] = "";
    int choice;

    while (1) {
        printf("\n--- МЕНЮ ---\n");
        printf("1) Указать файл данных (сейчас: %s)\n", filename[0] ? filename : "не выбран");
        printf("2) Задать границы нормы Q (сейчас: %.1f - %.1f)\n", settings.q_norm_min, settings.q_norm_max);
        printf("3) Выбрать источник: файл / stdin\n");
        printf("4) Запустить обработку\n");
        printf("0) Выход\n");
        printf("Выбор: ");

        if (scanf("%d", &choice) != 1) {
            printf("Ошибка ввода!\n");
            while (getchar() != '\n');
            continue;
        }
        while (getchar() != '\n');

        if (choice == 0) break;

        if (choice == 1) {
            printf("Введите имя файла: ");
            scanf("%255s", filename);
        }
        else if (choice == 2) {
            printf("Введите новые границы Q (min max): ");
            scanf("%lf %lf", &settings.q_norm_min, &settings.q_norm_max);
        }
        else if (choice == 3) {
            printf("Введите '-' для чтения из stdin или имя файла: ");
            scanf("%255s", filename);
        }
        else if (choice == 4) {
            if (strlen(filename) == 0) {
                fprintf(stderr, "Ошибка: Файл не выбран!\n");
                continue;
            }

            FILE* file = NULL;
            FILE* out_file = NULL; // Файл для записи результата
            int is_stdin = (strcmp(filename, "-") == 0);

            if (is_stdin) {
                file = stdin;
            }
            else {
                file = fopen(filename, "r");
                if (file == NULL) {
                    fprintf(stderr, "Ошибка: Не удалось открыть '%s'.\n", filename);
                    continue;
                }
            }

            // Открываем файл для записи
            out_file = fopen("report.txt", "w");
            if (out_file == NULL) {
                fprintf(stderr, "Ошибка: Не удалось создать файл report.txt!\n");
                if (!is_stdin) fclose(file);
                continue;
            }

            printf("\n--- НАЧАЛО ОБРАБОТКИ ---\n");

            // Инициализация статистики
            Statistics stats = { 0, 0.0, 1e9, -1e9 };

            double x;
            int read_status;
            int has_alarm = 0; // Флаг состояния программы

            while ((read_status = read_next(file, &x)) == 1) {
                if (x < settings.x_min_valid) {
                    report_record(out_file, stats.count + 1, x, 0, 0, 0, &settings);
                    continue;
                }

                double q = compute_q(x);
                ProcessState state = check_state(q, &settings);

                report_record(out_file, stats.count + 1, x, q, state, 1, &settings);

                // Обновляем статистику 
                update_stats(&stats, q);

                // Если есть хоть одно отклонение, ставим общий статус "ТРЕВОГА"
                if (state == STATE_DEVIATION) {
                    has_alarm = 1;
                }
            }

            // Вывод статистики
            print_statistics(out_file, &stats);

            // Вывод состояния программы
            printf("\n--- СОСТОЯНИЕ ПРОГРАММЫ ---\n");
            printf("Текущее состояние: %s\n", has_alarm ? "ТРЕВОГА (обнаружены отклонения)" : "НОРМА");
            if (out_file) {
                fprintf(out_file, "\n--- СОСТОЯНИЕ ПРОГРАММЫ ---\n");
                fprintf(out_file, "Текущее состояние: %s\n", has_alarm ? "ТРЕВОГА (обнаружены отклонения)" : "НОРМА");
            }

            if (read_status == -1) {
                fprintf(stderr, "\nВнимание: Некорректные данные в файле (не числа).\n");
            }

            if (!is_stdin) fclose(file);
            if (out_file) fclose(out_file);

            printf("\n(Результаты также сохранены в файл report.txt)\n");
        }
        else {
            fprintf(stderr, "Неверный пункт меню.\n");
        }
    }

    return 0;
}
