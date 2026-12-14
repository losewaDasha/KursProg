#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <locale.h>
#include <string.h>
#include "monitor.h"

static void clear_input_buffer(void) {
    int c;
    while ((c = getchar()) != '\n' && c != EOF) {}
}

static void print_menu(const char* filename, const Settings* s) {
    printf("\n--- МЕНЮ ---\n");
    printf("1) Указать файл данных (сейчас: %s)\n",
        filename[0] ? filename : "не выбран");
    printf("2) Задать границы нормы Q (сейчас: %.1f - %.1f)\n",
        s->q_norm_min, s->q_norm_max);
    printf("3) Задать порог ОДЗ X_MIN_VALID (сейчас: %.1f)\n",
        s->x_min_valid);
    printf("4) Режим вывода: %s\n",
        s->mode == OUTPUT_FULL ? "подробный" : "краткий");
    printf("5) Запустить обработку\n");
    printf("0) Выход\n");
    printf("Выбор: ");
}

static void handle_set_filename(char* filename) {
    printf("Введите имя файла (или '-' для ввода с клавиатуры): ");
    if (scanf("%255s", filename) != 1) {
        fprintf(stderr, "Ошибка ввода имени файла.\n");
    }
    clear_input_buffer();
}

static void handle_set_bounds(Settings* s) {
    double lo, hi;
    printf("Введите новые границы Q (min max): ");
    if (scanf("%lf %lf", &lo, &hi) != 2 || lo >= hi) {
        fprintf(stderr, "Ошибка: введите два числа, min < max.\n");
    }
    else {
        s->q_norm_min = lo;
        s->q_norm_max = hi;
    }
    clear_input_buffer();
}

static void handle_set_odz(Settings* s) {
    double val;
    printf("Введите новый порог ОДЗ (X_MIN_VALID, по умолчанию -1.0): ");
    if (scanf("%lf", &val) != 1) {
        fprintf(stderr, "Ошибка ввода порога.\n");
    }
    else {
        s->x_min_valid = val;
    }
    clear_input_buffer();
}

static void handle_toggle_mode(Settings* s) {
    s->mode = (s->mode == OUTPUT_FULL) ? OUTPUT_SHORT : OUTPUT_FULL;
    printf("Режим вывода переключён на: %s\n",
        s->mode == OUTPUT_FULL ? "подробный" : "краткий");
}

static FILE* open_input(const char* filename, int* is_stdin) {
    *is_stdin = (strcmp(filename, "-") == 0);
    if (*is_stdin) return stdin;

    FILE* f = fopen(filename, "r");
    if (!f) {
        fprintf(stderr, "Ошибка: Не удалось открыть файл '%s'.\n", filename);
        fprintf(stderr, "Подсказка: положите файл в папку с .exe (обычно x64\\Debug).\n");
    }
    return f;
}

static SystemState process_stream(FILE* in, FILE* out, Settings s,
    int is_stdin, Statistics* st) {
    st->count = 0;
    st->error_count = 0;
    st->deviation_count = 0;
    st->sum_q = 0.0;
    st->min_q = 1e9;
    st->max_q = -1e9;

    int record_no = 0;
    int has_alarm = 0;
    double x;
    int read_status;

    while ((read_status = read_next(in, &x, is_stdin)) == 1) {
        record_no++;

        if (x < s.x_min_valid) {
            st->error_count++;
            report_record(stdout, record_no, x, 0.0, STATE_DEVIATION, 0, s);
            report_record(out, record_no, x, 0.0, STATE_DEVIATION, 0, s);
            continue;
        }

        double q = compute_q(x);
        ProcessState state = check_state(q, s);

        report_record(stdout, record_no, x, q, state, 1, s);
        report_record(out, record_no, x, q, state, 1, s);

        update_stats(st, q);

        if (state == STATE_DEVIATION) {
            has_alarm = 1;
            st->deviation_count++;
        }
    }

    if (read_status == -1) {
        fprintf(stderr, "\nВнимание: Обнаружены некорректные данные (не числа).\n");
    }

    if (st->count == 0) {
        fprintf(stderr, "\nЗаписей не найдено (файл пуст или не содержит корректных данных).\n");
        return SYS_WARNING;
    }

    return has_alarm ? SYS_ALARM : SYS_NORM;
}

static void handle_run(const char* filename, const Settings* s) {
    if (strlen(filename) == 0) {
        fprintf(stderr, "Ошибка: файл не выбран!\n");
        return;
    }

    int is_stdin = 0;
    FILE* file = open_input(filename, &is_stdin);
    if (!file) return;

    FILE* out_file = fopen("report.txt", "w");
    if (!out_file) {
        fprintf(stderr, "Ошибка: Не удалось создать report.txt!\n");
        if (!is_stdin) fclose(file);
        return;
    }

    printf("\nСостояние программы: %s\n", system_state_name(SYS_WORK));
    if (is_stdin) {
        printf("Вводите числа X (каждое с новой строки).\n");
        printf("Для завершения ввода введите: end\n");
    }
    printf("\n--- НАЧАЛО ОБРАБОТКИ ---\n");

    Statistics stats;
    SystemState final_state = process_stream(file, out_file, *s, is_stdin, &stats);

    print_statistics(stdout, stats);
    print_statistics(out_file, stats);

    printf("\n--- СОСТОЯНИЕ ПРОГРАММЫ ---\n");
    printf("Текущее состояние: %s\n", system_state_name(final_state));
    if (final_state == SYS_ALARM) {
        printf("Причина: обнаружены отклонения Q за допустимые границы.\n");
    }
    else if (final_state == SYS_NORM) {
        printf("Причина: все значения Q в пределах нормы.\n");
    }

    fprintf(out_file, "\n--- СОСТОЯНИЕ ПРОГРАММЫ ---\n");
    fprintf(out_file, "Текущее состояние: %s\n", system_state_name(final_state));

    fclose(out_file);
    if (!is_stdin) fclose(file);

    printf("\n(Результаты сохранены в report.txt)\n");
}

int main(int argc, char* argv[]) {
    setlocale(LC_ALL, "Russian");

    Settings settings = { -1.0, 42.0, 58.0, OUTPUT_FULL };
    char filename[256] = "";

    if (argc > 1) {
        strncpy(filename, argv[1], sizeof(filename) - 1);
        filename[sizeof(filename) - 1] = '\0';
        printf("Файл из аргументов командной строки: %s\n", filename);
    }

    printf("Состояние программы: %s\n", system_state_name(SYS_INIT));

    int choice;
    for (;;) {
        print_menu(filename, &settings);

        if (scanf("%d", &choice) != 1) {
            fprintf(stderr, "Ошибка ввода! Введите номер пункта.\n");
            clear_input_buffer();
            continue;
        }
        clear_input_buffer();

        switch (choice) {
        case 0:
            printf("\nСостояние программы: %s\n", system_state_name(SYS_END));
            return 0;
        case 1: handle_set_filename(filename); break;
        case 2: handle_set_bounds(&settings); break;
        case 3: handle_set_odz(&settings); break;
        case 4: handle_toggle_mode(&settings); break;
        case 5: handle_run(filename, &settings); break;
        default:
            fprintf(stderr, "Неверный пункт меню.\n");
            break;
        }
    }
}
