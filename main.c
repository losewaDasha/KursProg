#define _CRT_SECURE_NO_WARNINGS
#include "monitor.h"
#include <math.h>
#include <locale.h>
#include <string.h>

/** Показывает меню, меняет настройки и запускает обработку. */
int main(int argc, char *argv[]) {
    Settings s = {-1.0, 40.0, 60.0, 1};
    char path[256] = "";
    setlocale(LC_ALL, "");
    setlocale(LC_NUMERIC, "C"); /* Дробная часть отделяется точкой. */

    if (argc > 1) {
        if (strlen(argv[1]) >= sizeof path) {
            puts("Слишком длинное имя файла.");
            return 1;
        }
        strcpy(path, argv[1]);
    }
    puts("Состояние программы: ИНИЦИАЛИЗАЦИЯ");

    for (;;) {
        printf("\n1) Источник: %s\n2) Границы Q: %.1f–%.1f\n"
               "3) Нижний порог X: %.1f\n4) Режим: %s\n"
               "5) Запустить обработку\n0) Выход\nВыбор: ",
               path[0] ? path : "не выбран", s.q_min, s.q_max, s.x_min,
               s.detailed ? "подробный" : "краткий");

        int choice, read = scanf("%1d", &choice);
        if (read == EOF) break;
        if (!finish_line() || read != 1 || choice < 0 || choice > 5) {
            puts("Введите номер от 0 до 5.");
            continue;
        }
        if (choice == 0) break;

        switch (choice) {
        case 1: {
            char name[256];
            printf("Имя файла или - для ввода с клавиатуры: ");
            read = scanf("%255s", name);
            if (finish_line() && read == 1) strcpy(path, name);
            else puts("Введите имя без пробелов (до 255 байт).");
            break;
        }
        case 2: {
            double lo, hi;
            printf("Нижняя и верхняя границы Q: ");
            read = scanf("%lf %lf", &lo, &hi);
            if (finish_line() && read == 2 && lo < hi && isfinite(lo) && isfinite(hi)) {
                s.q_min = lo;
                s.q_max = hi;
            } else puts("Нужны два конечных числа: min < max.");
            break;
        }
        case 3: {
            double x_min;
            printf("Нижний порог X: ");
            read = scanf("%lf", &x_min);
            if (finish_line() && read == 1 && x_min >= -1.0 && isfinite(x_min))
                s.x_min = x_min;
            else puts("Порог должен быть конечным числом не ниже -1.");
            break;
        }
        case 4: s.detailed = !s.detailed; break;
        case 5: run_monitor(path, s); break;
        }
        if (feof(stdin) || ferror(stdin)) break;
    }

    puts("\nСостояние программы: КОНЕЦ");
    return ferror(stdin) ? 1 : 0;
}
