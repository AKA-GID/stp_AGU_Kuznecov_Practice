#include "book.h"

#include <exception>
#include <iostream>
#include <stdexcept>

int main() {
    try {
        Book first("Война и мир", "Л. Толстой", 1869);
        Book second("1984", "Д. Оруэлл", 1949);

        std::cout << first.getInfo() << '\n';
        first.checkout();
        std::cout << first.getInfo() << '\n';
        first.returnBook();
        std::cout << first.getInfo() << '\n';
        std::cout << second.getInfo() << '\n';

        try {
            Book invalid("Будущая книга", "Автор", 3000);
        } catch (const std::invalid_argument& error) {
            std::cout << "Ошибка создания книги: " << error.what() << '\n';
        }

        try {
            Book invalid("", "Автор", 2000);
        } catch (const std::invalid_argument& error) {
            std::cout << "Ошибка создания книги: " << error.what() << '\n';
        }
    } catch (const std::exception& error) {
        std::cerr << "Ошибка: " << error.what() << '\n';
        return 1;
    }
    return 0;
}
