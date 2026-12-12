#include "console.h"            
#include "constants.h"         
#include <iostream>             
#include <string>               
#include <cstring>              
#include <cstdlib>              

// ---- Ввод целого числа с проверкой диапазона ----
int readInt(int lo, int hi, const std::string& prompt) {
    int v;                                          // сюда читаем число
    while (true) {                                  // бесконечный цикл, пока не введут правильно, а как по другому?
        std::cout << prompt;                        // печатаем приглашение
        if (std::cin >> v) {                        // попытка прочитать int
            if (v >= lo && v <= hi) {               // число в нужном диапазоне? 
                std::cin.ignore(INPUT_FLUSH_LIMIT, '\n');  // сбрасываем остаток строки до Enter
                return v;                           // возвращаем число
            }
            std::cout << "Ошибка! Число от " << lo << " до " << hi << ".\n";  // вне диапазона
        } else {                                    // не int (буквы, символы и т.п.)
            std::cout << "Ошибка! Введите целое число.\n";  // сообщение
            std::cin.clear();                       // сбросить флаг ошибки потока
            std::cin.ignore(INPUT_FLUSH_LIMIT, '\n');  // очистить буфер от мусора
        }
    }
}

// ---- Ввод строки с клавиатуры в char[] фиксированной длины ----
void readLine(char* out, int size, const std::string& prompt) {
    std::cout << prompt;                            // печатаем приглашение
    std::string in;                                 // буфер под строку
    std::getline(std::cin, in);                     // читаем строку до Enter
    std::strncpy(out, in.c_str(), size - 1);        // копируем не более size-1 байт
    out[size - 1] = '\0';                           // гарантированный нуль-терминатор
}

// ---- Формат времени: 8 -> "08:00", 14 -> "14:00" ----
std::string formatClock(int hour) {
    return (hour < 10 ? "0" : "") + std::to_string(hour) + ":00";  // ведущий ноль + час + ":00"
}

// ---- Очистка экрана (кросс-платформенно) ----
void clearScreen() {
#ifdef _WIN32                                        // если Windows
    system("cls");                                  // команда очистки в Windows, тут она нам на-е нужна...
#else                                               // иначе (Linux/Mac) а это нам позязя
    system("clear");                                // команда очистки в Unix
#endif
}