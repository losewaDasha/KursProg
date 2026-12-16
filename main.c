#define _CRT_SECURE_NO_WARNINGS
#include <locale.h>
#include <string.h>
#include "app.h"

/**
 * @brief Запускает меню и обрабатывает команды пользователя.
 * @param argc количество аргументов
 * @param argv аргументы, второй элемент — путь или «-»
 * @return 0 при штатном завершении.
 */
int main(int argc, char* argv[]) {
    setlocale(LC_ALL, "");
    setlocale(LC_NUMERIC, "C");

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

        int read_status = read_menu_choice(&choice);
        if (read_status == EOF) {
            printf("\nСостояние программы: %s\n", system_state_name(SYS_END));
            return 0;
        }
        if (read_status != 1) {
            fprintf(stderr, "Ошибка ввода! Введите номер пункта.\n");
            continue;
        }

        switch (choice) {
        case 0:
            printf("\nСостояние программы: %s\n", system_state_name(SYS_END));
            return 0;
        case 1: handle_set_filename(filename); break;
        case 2: handle_set_bounds(&settings); break;
        case 3: handle_set_odz(&settings); break;
        case 4: handle_toggle_mode(&settings); break;
        case 5:
            handle_run(filename, &settings);
            if (feof(stdin) || ferror(stdin)) {
                printf("\nСостояние программы: %s\n", system_state_name(SYS_END));
                return 0;
            }
            break;
        default:
            fprintf(stderr, "Неверный пункт меню.\n");
            break;
        }
    }
}
