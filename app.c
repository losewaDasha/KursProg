#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <float.h>
#include <string.h>
#include "app.h"

/**
 * @brief Удаляет остаток строки меню из stdin.
 */
void clear_input_buffer(void) {
    int c;
    while ((c = getchar()) != '\n' && c != EOF) {}
}

/**
 * @brief Показывает меню с текущими настройками.
 * @param filename имя файла или «-»
 * @param s настройки
 */
void print_menu(const char* filename, const Settings* s) {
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

/**
 * @brief Запрашивает и обновляет имя входного файла.
 * @param filename изменяемый буфер на 256 байт
 */
void handle_set_filename(char filename[256]) {
    printf("Введите имя файла (или '-' для ввода с клавиатуры): ");
    if (scanf("%255s", filename) != 1) {
        fprintf(stderr, "Ошибка ввода имени файла.\n");
    }
    clear_input_buffer();
}

/**
 * @brief Запрашивает и обновляет допустимые границы Q.
 * @param s изменяемые настройки
 */
void handle_set_bounds(Settings* s) {
    double lo, hi;
    printf("Введите новые границы Q (min max): ");
    if (scanf("%lf %lf", &lo, &hi) != 2 ||
            !(lo >= -DBL_MAX && lo < hi && hi <= DBL_MAX)) {
        fprintf(stderr, "Ошибка: введите два числа, min < max.\n");
    }
    else {
        s->q_norm_min = lo;
        s->q_norm_max = hi;
    }
    clear_input_buffer();
}

/**
 * @brief Обновляет порог ОДЗ, не допуская значений ниже -1.
 * @param s изменяемые настройки
 */
void handle_set_odz(Settings* s) {
    double val;
    printf("Введите новый порог ОДЗ (X_MIN_VALID, по умолчанию -1.0): ");
    if (scanf("%lf", &val) != 1 || !(val >= -1.0 && val <= DBL_MAX)) {
        fprintf(stderr, "Ошибка: порог должен быть конечным числом не ниже -1.0.\n");
    }
    else {
        s->x_min_valid = val;
    }
    clear_input_buffer();
}

/**
 * @brief Переключает подробный и краткий режимы вывода.
 * @param s изменяемые настройки
 */
void handle_toggle_mode(Settings* s) {
    s->mode = (s->mode == OUTPUT_FULL) ? OUTPUT_SHORT : OUTPUT_FULL;
    printf("Режим вывода переключён на: %s\n",
        s->mode == OUTPUT_FULL ? "подробный" : "краткий");
}

/**
 * @brief Открывает файл или выбирает stdin для «-».
 * @param filename путь к файлу или «-»
 * @return Входной поток или NULL при ошибке.
 */
FILE* open_input(const char* filename) {
    if (strcmp(filename, "-") == 0) return stdin;

    FILE* f = fopen(filename, "r");
    if (!f) {
        fprintf(stderr, "Ошибка: Не удалось открыть файл '%s'.\n", filename);
        fprintf(stderr, "Проверьте путь к файлу и права доступа.\n");
    }
    return f;
}

/**
 * @brief Обрабатывает поток и собирает статистику по Q.
 * @param in входной поток
 * @param out файл отчёта
 * @param s настройки
 * @param st выходная статистика
 * @return Итоговое состояние обработки.
 */
SystemState process_stream(FILE* in, FILE* out, Settings s, Statistics* st) {
    st->count = 0;
    st->error_count = 0;
    st->deviation_count = 0;
    st->sum_q = 0.0;
    st->min_q = 0.0;
    st->max_q = 0.0;

    int record_no = 0;
    int has_alarm = 0;
    double x;
    int read_status;

    while ((read_status = read_next(in, &x)) == 1) {
        record_no++;

        if (x < s.x_min_valid) {
            st->error_count++;
            report_record(stdout, out, record_no, x, 0.0, STATE_DEVIATION, RECORD_ODZ_ERROR, s);
            continue;
        }

        double q = compute_q(x);
        ProcessState state = check_state(q, s);

        report_record(stdout, out, record_no, x, q, state, RECORD_VALID, s);

        update_stats(st, q);

        if (state == STATE_DEVIATION) {
            has_alarm = 1;
            st->deviation_count++;
        }
    }

    if (read_status == -1) {
        if (in == stdin) clear_input_buffer();
        fprintf(stderr, "\nВнимание: некорректные данные; ввод остановлен.\n");
    }

    if (read_status == -2) {
        fprintf(stderr, "\nОшибка чтения входного потока.\n");
    }
    if (read_status < 0 && !has_alarm) {
        return SYS_WARNING;
    }
    if (st->count == 0) {
        fprintf(stderr, "\nЗаписей не найдено (файл пуст или не содержит корректных данных).\n");
        return SYS_WARNING;
    }

    return has_alarm ? SYS_ALARM : SYS_NORM;
}

/**
 * @brief Запускает обработку, записывает и закрывает отчёт.
 * @param filename путь или «-»
 * @param s настройки
 */
void handle_run(const char* filename, const Settings* s) {
    if (filename[0] == '\0') {
        fprintf(stderr, "Ошибка: файл не выбран!\n");
        return;
    }

    FILE* file = open_input(filename);
    if (!file) return;
    int is_stdin = (file == stdin);

    FILE* out_file = fopen("report.txt", "w");
    if (!out_file) {
        fprintf(stderr, "Ошибка: Не удалось создать report.txt!\n");
        if (!is_stdin) fclose(file);
        return;
    }

    printf("\nСостояние программы: %s\n", system_state_name(SYS_WORK));
    if (is_stdin) {
        printf("Вводите числа X (каждое с новой строки).\n");
        printf("Чтобы завершить ввод: Ctrl+D (Linux/macOS) или Ctrl+Z и Enter (Windows)\n");
    }
    printf("\n--- НАЧАЛО ОБРАБОТКИ ---\n");

    Statistics stats;
    SystemState final_state = process_stream(file, out_file, *s, &stats);

    print_statistics(stdout, out_file, stats);
    emit(stdout, out_file, "\n--- СОСТОЯНИЕ ПРОГРАММЫ ---\n");
    emit(stdout, out_file, "Текущее состояние: %s\n", system_state_name(final_state));
    if (final_state == SYS_ALARM) {
        emit(stdout, out_file, "Причина: обнаружены отклонения Q за допустимые границы.\n");
    }
    else if (final_state == SYS_NORM) {
        emit(stdout, out_file, "Причина: все значения Q в пределах нормы.\n");
    }

    fclose(out_file);
    if (!is_stdin) fclose(file);

    printf("\n(Результаты сохранены в report.txt)\n");
}

/**
 * @brief Читает строку выбора меню и удаляет её остаток.
 * @param choice выходной номер пункта
 * @return 1 при успехе, 0 при неверном выборе, EOF в конце ввода или при ошибке чтения.
 */
int read_menu_choice(int* choice) {
    int result = scanf(" %1d", choice);
    if (result == EOF) return EOF;
    if (result != 1) {
        clear_input_buffer();
        return 0;
    }
    scanf("%*[ \t\r]");
    int terminator = getchar();
    if (terminator == '\n' || terminator == EOF) return 1;
    clear_input_buffer();
    return 0;
}
