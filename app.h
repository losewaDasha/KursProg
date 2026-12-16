#ifndef APP_H
#define APP_H

#include "monitor.h"

/**
 * @brief Удаляет остаток строки меню из stdin.
 */
void clear_input_buffer(void);

/**
 * @brief Показывает меню с текущими настройками.
 * @param filename имя файла или «-»
 * @param s настройки
 */
void print_menu(const char* filename, const Settings* s);

/**
 * @brief Запрашивает и обновляет имя входного файла.
 * @param filename изменяемый буфер на 256 байт
 */
void handle_set_filename(char filename[256]);

/**
 * @brief Запрашивает и обновляет допустимые границы Q.
 * @param s изменяемые настройки
 */
void handle_set_bounds(Settings* s);

/**
 * @brief Обновляет порог ОДЗ, не допуская значений ниже -1.
 * @param s изменяемые настройки
 */
void handle_set_odz(Settings* s);

/**
 * @brief Переключает подробный и краткий режимы вывода.
 * @param s изменяемые настройки
 */
void handle_toggle_mode(Settings* s);

/**
 * @brief Открывает файл или выбирает stdin для «-».
 * @param filename путь к файлу или «-»
 * @return Входной поток или NULL при ошибке.
 */
FILE* open_input(const char* filename);

/**
 * @brief Обрабатывает поток и собирает статистику по Q.
 * @param in входной поток
 * @param out файл отчёта
 * @param s настройки
 * @param st выходная статистика
 * @return Итоговое состояние обработки.
 */
SystemState process_stream(FILE* in, FILE* out, Settings s, Statistics* st);

/**
 * @brief Запускает обработку, записывает и закрывает отчёт.
 * @param filename путь или «-»
 * @param s настройки
 */
void handle_run(const char* filename, const Settings* s);

/**
 * @brief Читает строку выбора меню и удаляет её остаток.
 * @param choice выходной номер пункта
 * @return 1 при успехе, 0 при неверном выборе, EOF в конце ввода или при ошибке чтения.
 */
int read_menu_choice(int* choice);

#endif
