#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <locale.h>
#include "monitor.h"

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

