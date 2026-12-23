#include "monitor.h"
#include <math.h>
#include <string.h>

int finish_line(void) {
    int c, clean = 1;
    while ((c = getchar()) != '\n' && c != EOF)
        if (c != ' ' && c != '\t' && c != '\r') clean = 0;
    return clean;
}

double compute_q(double x) {
    if (x < 0.0) return 6.0 * sqrt(x + 1.0) + 5.0;
    if (x <= 8.0) return 2.0 * (x - 4.0) + 50.0;
    return 0.25 * (x - 8.0) * (x - 8.0) + 55.0;
}

ReadResult read_next(FILE *in, double *x) {
    int read = fscanf(in, "%lf", x);
    if (ferror(in)) return READ_ERROR;
    if (read == 1 && isfinite(*x)) return READ_OK;
    if (read == EOF) return READ_END;
    if (in == stdin) {
        char command[256];
        if (fgets(command, sizeof command, stdin) != NULL) {
            if (read == 0 && strcmp(command, "end\n") == 0)
                return READ_END;
            if (strchr(command, '\n') == NULL) finish_line();
        }
    }
    return READ_BAD;
}

int print_record(FILE *out, int number, double x, double q, Settings s) {
    if (x < s.x_min) {
        fprintf(out, "[%d] X=%.2f ОШИБКА: X < %.2f\n", number, x, s.x_min);
        return 0;
    }

    int deviation = q < s.q_min || q > s.q_max;
    fprintf(out, "[%d] X=%.2f Q=%.2f %s", number, x, q, deviation ? "ОТКЛОНЕНИЕ" : "НОРМА");
    if (deviation && s.detailed) {
        if (q < s.q_min) fprintf(out, " (Q < %.2f)", s.q_min);
        else fprintf(out, " (Q > %.2f)", s.q_max);
    }
    fputc('\n', out);
    return deviation;
}

void add_result(Statistics *st, double q, int deviation) {
    if (st->count == 0 || q < st->min) st->min = q;
    if (st->count == 0 || q > st->max) st->max = q;
    st->count++;
    st->sum += q;
    st->deviations += deviation;
}

void print_summary(FILE *out, Statistics st, ReadResult result) {
    if (result == READ_BAD) fputs("Обработка остановлена: ожидалось число с десятичной точкой.\n", out);
    if (result == READ_TOO_LARGE) fputs("Обработка остановлена: число слишком велико.\n", out);
    if (result == READ_ERROR) fputs("Обработка остановлена: ошибка чтения.\n", out);
    fprintf(out, "\nКорректных записей: %d; ошибок ОДЗ: %d; отклонений: %d\n",
            st.count, st.errors, st.deviations);
    if (st.count != 0) {
        fprintf(out, "Минимум Q: %.2f; максимум Q: %.2f\nСреднее Q: %.2f; размах: %.2f\n",
                st.min, st.max, st.sum / st.count, st.max - st.min);
    } else fputs("Записей для расчёта статистики не найдено.\n", out);
    const char *state = "НОРМА";
    if (st.count == 0 || result != READ_END) state = "ПРЕДУПРЕЖДЕНИЕ";
    if (st.deviations > 0) state = "ТРЕВОГА";
    fprintf(out, "Текущее состояние: %s\n", state);
}

void run_monitor(const char *path, Settings s) {
    if (!path[0]) {
        puts("Сначала укажите источник данных.");
        return;
    }
    /* Не выбираем выходной файл (в том числе с префиксом пути) как входной. */
    const char *name = path;
    for (const char *p = path; *p; ++p)
        if (*p == '/' || *p == '\\') name = p + 1;
    if (strcmp(name, "report.txt") == 0) {
        puts("Выберите входной файл, отличный от report.txt.");
        return;
    }

    FILE *in = strcmp(path, "-") == 0 ? stdin : fopen(path, "r");
    if (!in) {
        fprintf(stderr, "Не удалось открыть: %s\n", path);
        return;
    }
    FILE *out = fopen("report.txt", "w");
    if (!out) {
        puts("Не удалось создать report.txt.");
        if (in != stdin) fclose(in);
        return;
    }

    puts("Состояние программы: РАБОТА");
    if (in == stdin) puts("Вводите X. Для завершения введите end и нажмите Enter.");

    Statistics st = {0};
    ReadResult result;
    double x;
    int number = 0;
    while ((result = read_next(in, &x)) == READ_OK) {
        double q = x < s.x_min ? 0.0 : compute_q(x);
        if (!isfinite(st.sum + q)) {
            result = READ_TOO_LARGE;
            break;
        }

        number++;
        int deviation = print_record(stdout, number, x, q, s);
        print_record(out, number, x, q, s);
        if (x < s.x_min) st.errors++;
        else add_result(&st, q, deviation);
    }

    print_summary(stdout, st, result);
    print_summary(out, st, result);
    if (in != stdin) fclose(in);
    int failed = ferror(out);
    if (fclose(out) != 0 || failed) puts("Не удалось сохранить report.txt.");
    else puts("Результаты сохранены в report.txt.");
}
