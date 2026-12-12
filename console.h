#pragma once                                    // защита от двойного включения: если файл уже подключён — второй раз не читается

#include <string>                               // для объявлений функций ниже

int         readInt(int lo, int hi, const std::string& prompt);           // ввод целого числа в диапазоне [lo, hi] с заранее заготовленым соо перед вводом
void        readLine(char* out, int size, const std::string& prompt);     // ввод строки с клавиатуры в буфер out (макс. size-1 байт)
std::string formatClock(int hour);                                        // форматирование часа в строку "HH:00" (например 8 -> "08:00")
void        clearScreen();                                                // очистка экрана (cls на Windows, clear на Linux/Mac) (я не знаю на что вообще делать, так что если что у меня несколько ОС, и иногда я делаю это все на разных, так просто надо для меня, дома ток окно-вс)