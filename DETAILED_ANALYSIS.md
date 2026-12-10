# Практическая №8: подробный разбор — массивы, std::array, устройство std::vector и Library

Это учебный разбор **существующей реализации** из ветки [`Practice_eight`](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/tree/Practice_eight). Исходный код не изменён. Указанные номера строк относятся к коммиту [`a217275`](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/tree/a21727564484633655dfaa125e6d49586adff19d); при будущих изменениях ориентируйтесь также на имена функций.

Как читать: сначала общая идея и формулы, затем таблицы разбора по строкам и раскрываемые листинги, после них — поведение во время исполнения, принципы проектирования, ограничения и вопросы для защиты. Примеры улучшений помечены отдельно и не выдаются за уже реализованный код. Общие сведения о синтаксисе, памяти и сборке: [справочник C++](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/main/CPP_REFERENCE.md).

## Содержание

- [1. Что сравнивается в работе](#section-1)
- [2. Книга и инварианты](#section-2)
- [3. Формула среднего числа страниц](#section-3)
- [4. Разбор исходников](#section-4)
- [5. C-массив: что теряется при передаче в функцию](#section-5)
- [6. Устройство std::vector под капотом](#section-6)
- [7. std::array и std::vector: критерий выбора](#section-7)
- [8. Принципы и паттерны](#section-8)
- [9. Проверки и вопросы для защиты](#section-9)
- [10. Сборка](#section-10)
- [Приложение: разбор тестового файла и автоматической проверки](#section-11)

<a id="section-1"></a>

## 1. Что сравнивается в работе

Один тип Book используется в трёх способах хранения:

| Свойство | `Book books[5]` | `std::array<Book,5>` | `std::vector<Book>` |
|---|---|---|---|
| Число элементов | Фиксировано | Фиксировано и входит в тип | Меняется во время исполнения |
| Хранение Book подряд | Да | Да | Да |
| Собственный size() | Нет | Да | Да |
| Проверенный доступ at() | Нет | Да | Да |
| Добавление push_back() | Нет | Нет | Да |
| Передача по const-ссылке сохраняет размер | Возможна специальным типом ссылки на массив | Да, размер входит в тип | Да, размер хранит контейнер |
| Автоматическое управление элементами | Да, по времени жизни массива | Да | Да, плюс динамический буфер |

`std::vector` здесь не геометрический Vector2D из №6–7. Это контейнер Book, у которого нет геометрической длины или направления. Его size() — количество книг, а не √(x²+y²).

Класс Library прячет vector за операциями «добавить книгу», «удалить по индексу», «узнать число книг», «напечатать». Это позволяет клиенту думать о библиотеке, а не о конкретных деталях массива.

<a id="section-2"></a>

## 2. Книга и инварианты

```text
title непустое AND author непустое
1450 ≤ year ≤ 2025
pages > 0
```

В этой ветке Book не имеет доступности, сеттеров или виртуальных методов. Нельзя переносить описание интерфейса из №5 без проверки: в №8 используется сокращённый тип. Доступность возвращается в №9 как расширение.

Конструктор без аргументов отсутствует намеренно: книга должна иметь осмысленные обязательные данные. Это влияет на создание массивов и увеличение vector — каждый существующий элемент обязан быть корректным Book.

<a id="section-3"></a>

## 3. Формула среднего числа страниц

Для n книг с p₁,…,pₙ страницами арифметическое среднее:

```text
average = (p₁ + p₂ + ... + pₙ) / n
```

Для данных из main:

```text
1225 + 328 + 310 + 412 + 255 = 2530
2530 / 5 = 506 страниц
```

В C++ деление двух целых отбрасывает дробную часть. `static_cast<double>(total_pages)` переводит числитель в double **до** деления; второй операнд тоже участвует в арифметике с плавающей точкой. Писать `static_cast<double>(total_pages / size)` поздно: дробь уже потеряна при целочисленном делении.

Для n=0 математическое среднее не определено. Перегрузка для C-массива в коде выбрала соглашение возвращать 0.0. Это политика API, а не математический результат. Перегрузка для `std::array<Book,5>` имеет фиксированно пять элементов, поэтому отдельной проверки нуля не содержит.

При большом числе страниц сумма в int может переполниться ещё до преобразования в double. Для общего приложения можно выбрать более широкий аккумулятор и проверить ограничения; маленький учебный набор безопасен по величине.

<a id="section-4"></a>

## 4. Разбор исходников

### `Book.h`

[Открыть исходник](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/a21727564484633655dfaa125e6d49586adff19d/Book.h).

| Строки | Что происходит и зачем |
|---|---|
| [1–4](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/a21727564484633655dfaa125e6d49586adff19d/Book.h#L1) | Include guard и string. Поля string должны иметь доступное определение типа. |
| [6–8](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/a21727564484633655dfaa125e6d49586adff19d/Book.h#L6) | Объявлен Book с четырьмя обязательными аргументами; отдельного Book() нет. |
| [10–14](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/a21727564484633655dfaa125e6d49586adff19d/Book.h#L10) | Const-геттеры: строки по const-ссылке, числа по значению. Description возвращает новый текст. |
| [16–21](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/a21727564484633655dfaa125e6d49586adff19d/Book.h#L16) | Два строковых и два целых поля private; у вызывающего кода нет прямой записи. |
| [23](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/a21727564484633655dfaa125e6d49586adff19d/Book.h#L23) | Закрытие include guard. |

<details>
<summary>Полный исходник с номерами строк</summary>

```text
  1 | #ifndef BOOK_H
  2 | #define BOOK_H
  3 |
  4 | #include <string>
  5 |
  6 | class Book {
  7 | public:
  8 |     Book(std::string title, std::string author, int year, int pages);
  9 |
 10 |     const std::string& title() const;
 11 |     const std::string& author() const;
 12 |     int year() const;
 13 |     int pages() const;
 14 |     std::string description() const;
 15 |
 16 | private:
 17 |     std::string title_;
 18 |     std::string author_;
 19 |     int year_;
 20 |     int pages_;
 21 | };
 22 |
 23 | #endif // BOOK_H
```

</details>

### `Book.cpp`

[Открыть исходник](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/a21727564484633655dfaa125e6d49586adff19d/Book.cpp).

| Строки | Что происходит и зачем |
|---|---|
| [1–4](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/a21727564484633655dfaa125e6d49586adff19d/Book.cpp#L1) | stdexcept для invalid_argument, utility для std::move. |
| [6–7](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/a21727564484633655dfaa125e6d49586adff19d/Book.cpp#L6) | Строковые параметры принимаются по значению, затем перемещаются в поля; числовые поля копируются. |
| [8–10](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/a21727564484633655dfaa125e6d49586adff19d/Book.cpp#L8) | Ранний отказ для пустого названия или автора. После исключения полный Book не считается созданным. |
| [11–13](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/a21727564484633655dfaa125e6d49586adff19d/Book.cpp#L11) | Год от 1450 до 2025 включительно — сохранённая учебная граница, не текущий системный год. |
| [14–17](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/a21727564484633655dfaa125e6d49586adff19d/Book.cpp#L14) | Количество страниц должно быть больше нуля. Гарантия проверяется до успешного окончания конструктора. |
| [19–33](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/a21727564484633655dfaa125e6d49586adff19d/Book.cpp#L19) | Определения четырёх геттеров: читать можно и const Book. |
| [35–38](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/a21727564484633655dfaa125e6d49586adff19d/Book.cpp#L35) | Description включает название, автора, год и число страниц; это отличается от сокращённого описания №5. |

<details>
<summary>Полный исходник с номерами строк</summary>

```text
  1 | #include "Book.h"
  2 |
  3 | #include <stdexcept>
  4 | #include <utility>
  5 |
  6 | Book::Book(std::string title, std::string author, int year, int pages)
  7 |     : title_(std::move(title)), author_(std::move(author)), year_(year), pages_(pages) {
  8 |     if (title_.empty() || author_.empty()) {
  9 |         throw std::invalid_argument("Book title and author cannot be empty");
 10 |     }
 11 |     if (year_ < 1450 || year_ > 2025) {
 12 |         throw std::invalid_argument("Book year must be between 1450 and 2025");
 13 |     }
 14 |     if (pages_ <= 0) {
 15 |         throw std::invalid_argument("Book must have at least one page");
 16 |     }
 17 | }
 18 |
 19 | const std::string& Book::title() const {
 20 |     return title_;
 21 | }
 22 |
 23 | const std::string& Book::author() const {
 24 |     return author_;
 25 | }
 26 |
 27 | int Book::year() const {
 28 |     return year_;
 29 | }
 30 |
 31 | int Book::pages() const {
 32 |     return pages_;
 33 | }
 34 |
 35 | std::string Book::description() const {
 36 |     return title_ + " by " + author_ + " (" + std::to_string(year_) +
 37 |            ", " + std::to_string(pages_) + " pages)";
 38 | }
```

</details>

### `library.h`

[Открыть исходник](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/a21727564484633655dfaa125e6d49586adff19d/library.h).

| Строки | Что происходит и зачем |
|---|---|
| [1–7](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/a21727564484633655dfaa125e6d49586adff19d/library.h#L1) | vector хранит Book по значению, поэтому подключён его полный заголовок; iosfwd достаточно для объявления ostream&. |
| [9–11](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/a21727564484633655dfaa125e6d49586adff19d/library.h#L9) | Library()=default просит компилятор сгенерировать конструктор. Пустой vector не содержит ни одного Book, поэтому Book() для него не нужен. |
| [13–15](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/a21727564484633655dfaa125e6d49586adff19d/library.h#L13) | Небольшой публичный API. add получает готовую книгу по const-ссылке; id в remove — индекс. |
| [17](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/a21727564484633655dfaa125e6d49586adff19d/library.h#L17) | Свободный friend-оператор может читать private-вектор, но не становится методом Library. |
| [19–23](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/a21727564484633655dfaa125e6d49586adff19d/library.h#L19) | Library владеет vector, vector владеет своими Book. Комментарий объясняет выбор динамического контейнера. |
| [25](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/a21727564484633655dfaa125e6d49586adff19d/library.h#L25) | Конец защиты заголовка. |

<details>
<summary>Полный исходник с номерами строк</summary>

```text
  1 | #ifndef LIBRARY_H
  2 | #define LIBRARY_H
  3 |
  4 | #include <iosfwd>
  5 | #include <vector>
  6 |
  7 | #include "Book.h"
  8 |
  9 | class Library {
 10 | public:
 11 |     Library() = default;
 12 |
 13 |     void add(const Book& book);
 14 |     void remove(int id);
 15 |     std::size_t size() const;
 16 |
 17 |     friend std::ostream& operator<<(std::ostream& os, const Library& library);
 18 |
 19 | private:
 20 |     // vector растёт по мере добавления и хранит только существующие книги;
 21 |     // массивы фиксированного размера тратят место или ограничивают вместимость.
 22 |     std::vector<Book> books_;
 23 | };
 24 |
 25 | #endif // LIBRARY_H
```

</details>

### `library.cpp`

[Открыть исходник](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/a21727564484633655dfaa125e6d49586adff19d/library.cpp).

| Строки | Что происходит и зачем |
|---|---|
| [1–3](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/a21727564484633655dfaa125e6d49586adff19d/library.cpp#L1) | Подключены интерфейс и конкретные операции вывода ostream. |
| [5–7](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/a21727564484633655dfaa125e6d49586adff19d/library.cpp#L5) | push_back(book) копирует книгу: параметр const Book& — lvalue, а не разрешённый для обычного move неконстантный rvalue. |
| [9–14](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/a21727564484633655dfaa125e6d49586adff19d/library.cpp#L9) | Сначала проверяется отрицательность id, затем безопасное преобразование к size_t и верхняя граница. Допустимый элемент удаляется erase. |
| [16–18](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/a21727564484633655dfaa125e6d49586adff19d/library.cpp#L16) | size возвращает текущее количество живых элементов, а не резерв памяти. |
| [20–28](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/a21727564484633655dfaa125e6d49586adff19d/library.cpp#L20) | Индексный цикл печатает description каждой книги; перевод строки ставится только между книгами, поток возвращается по ссылке. |

<details>
<summary>Полный исходник с номерами строк</summary>

```text
  1 | #include "library.h"
  2 |
  3 | #include <ostream>
  4 |
  5 | void Library::add(const Book& book) {
  6 |     books_.push_back(book);
  7 | }
  8 |
  9 | void Library::remove(int id) {
 10 |     if (id < 0 || static_cast<std::size_t>(id) >= books_.size()) {
 11 |         return;
 12 |     }
 13 |     books_.erase(books_.begin() + id);
 14 | }
 15 |
 16 | std::size_t Library::size() const {
 17 |     return books_.size();
 18 | }
 19 |
 20 | std::ostream& operator<<(std::ostream& os, const Library& library) {
 21 |     for (std::size_t i = 0; i < library.books_.size(); ++i) {
 22 |         if (i != 0) {
 23 |             os << '\n';
 24 |         }
 25 |         os << library.books_[i].description();
 26 |     }
 27 |     return os;
 28 | }
```

</details>

### `main.cpp`

[Открыть исходник](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/a21727564484633655dfaa125e6d49586adff19d/main.cpp).

| Строки | Что происходит и зачем |
|---|---|
| [1–9](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/a21727564484633655dfaa125e6d49586adff19d/main.cpp#L1) | Заголовки контейнеров и вывод; helpers находятся в безымянном namespace и не экспортируются из этой единицы трансляции. |
| [10–20](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/a21727564484633655dfaa125e6d49586adff19d/main.cpp#L10) | Параметр `const Book books[]` в функции корректируется до `const Book*`; размер передаётся отдельно. Пустой ввод даёт 0.0, иначе считается сумма и среднее. |
| [22–28](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/a21727564484633655dfaa125e6d49586adff19d/main.cpp#L22) | Перегруженная average_pages принимает const-ссылку на std::array<Book,5>; размер входит в тип, элементы не копируются. |
| [30–35](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/a21727564484633655dfaa125e6d49586adff19d/main.cpp#L30) | Печать vector через range-for по const-ссылкам. Закрывается namespace вспомогательных функций. |
| [37–49](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/a21727564484633655dfaa125e6d49586adff19d/main.cpp#L37) | Созданы и выведены пять элементов C-массива, затем вычислено среднее 506. |
| [50–53](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/a21727564484633655dfaa125e6d49586adff19d/main.cpp#L50) | Комментарии показывают опасность неправильного размера; выход за границы оставлен закомментированным. |
| [55–70](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/a21727564484633655dfaa125e6d49586adff19d/main.cpp#L55) | std::array инициализируется пятью Book, обходится индексно и range-for. const auto& не копирует книгу. |
| [71–76](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/a21727564484633655dfaa125e6d49586adff19d/main.cpp#L71) | at(7) проверяет индекс и бросает out_of_range; catch выводит сообщение и продолжает программу. |
| [78–87](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/a21727564484633655dfaa125e6d49586adff19d/main.cpp#L78) | vector создаётся из трёх книг, затем расширяется двумя push_back до размера 5. |
| [89–93](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/a21727564484633655dfaa125e6d49586adff19d/main.cpp#L89) | pop_back удаляет Foundation; erase(begin()+1) удаляет 1984 и сдвигает оставшиеся книги. |
| [95–103](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/a21727564484633655dfaa125e6d49586adff19d/main.cpp#L95) | resize(5, готовая книга) добавляет две копии Unknown; erase хвоста с индекса 2 уменьшает число элементов до двух. |
| [105–117](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/a21727564484633655dfaa125e6d49586adff19d/main.cpp#L105) | Library получает четыре книги; remove(1) удаляет 1984. После этого размер 3 и сохраняются War and Peace, The Hobbit, Dune. |

<details>
<summary>Полный исходник с номерами строк</summary>

```text
  1 | #include <array>
  2 | #include <iostream>
  3 | #include <stdexcept>
  4 | #include <vector>
  5 |
  6 | #include "Book.h"
  7 | #include "library.h"
  8 |
  9 | namespace {
 10 | double average_pages(const Book books[], std::size_t size) {
 11 |     if (size == 0) {
 12 |         return 0.0;
 13 |     }
 14 |
 15 |     int total_pages = 0;
 16 |     for (std::size_t i = 0; i < size; ++i) {
 17 |         total_pages += books[i].pages();
 18 |     }
 19 |     return static_cast<double>(total_pages) / size;
 20 | }
 21 |
 22 | double average_pages(const std::array<Book, 5>& books) {
 23 |     int total_pages = 0;
 24 |     for (const Book& book : books) {
 25 |         total_pages += book.pages();
 26 |     }
 27 |     return static_cast<double>(total_pages) / books.size();
 28 | }
 29 |
 30 | void print_books(const std::vector<Book>& books) {
 31 |     for (const Book& book : books) {
 32 |         std::cout << book.description() << '\n';
 33 |     }
 34 | }
 35 | } // namespace
 36 |
 37 | int main() {
 38 |     std::cout << "=== C-style array ===\n";
 39 |     Book c_books[5] = {
 40 |         Book("War and Peace", "Leo Tolstoy", 1869, 1225),
 41 |         Book("1984", "George Orwell", 1949, 328),
 42 |         Book("The Hobbit", "J.R.R. Tolkien", 1937, 310),
 43 |         Book("Dune", "Frank Herbert", 1965, 412),
 44 |         Book("Foundation", "Isaac Asimov", 1951, 255)
 45 |     };
 46 |     for (int i = 0; i < 5; ++i) {
 47 |         std::cout << c_books[i].description() << '\n';
 48 |     }
 49 |     std::cout << "Average pages: " << average_pages(c_books, 5) << '\n';
 50 |     // Размер C-массива теряется при передаче в функцию: его приходится
 51 |     // передавать отдельно. Ошибочный size может привести к чтению за границами.
 52 |     // c_books[7] = Book("Fake", "Nobody", 2000, 100); // Не запускать: неопределённое поведение.
 53 |     // std::array::at() проверяет индекс и сообщает об ошибке исключением.
 54 |
 55 |     std::cout << "\n=== std::array ===\n";
 56 |     const std::array<Book, 5> books = {{
 57 |         Book("War and Peace", "Leo Tolstoy", 1869, 1225),
 58 |         Book("1984", "George Orwell", 1949, 328),
 59 |         Book("The Hobbit", "J.R.R. Tolkien", 1937, 310),
 60 |         Book("Dune", "Frank Herbert", 1965, 412),
 61 |         Book("Foundation", "Isaac Asimov", 1951, 255)
 62 |     }};
 63 |     for (std::size_t i = 0; i < books.size(); ++i) {
 64 |         std::cout << books[i].description() << '\n';
 65 |     }
 66 |     std::cout << "Same books using range-based for:\n";
 67 |     for (const auto& book : books) {
 68 |         std::cout << book.description() << '\n';
 69 |     }
 70 |     std::cout << "Average pages: " << average_pages(books) << '\n';
 71 |     try {
 72 |         (void)books.at(7);
 73 |     } catch (const std::out_of_range& error) {
 74 |         std::cout << "at() caught an invalid index: " << error.what() << '\n';
 75 |     }
 76 |     // operator[] не проверяет индекс; at() проверяет и выбрасывает out_of_range.
 77 |
 78 |     std::cout << "\n=== std::vector ===\n";
 79 |     std::vector<Book> collection = {
 80 |         Book("War and Peace", "Leo Tolstoy", 1869, 1225),
 81 |         Book("1984", "George Orwell", 1949, 328),
 82 |         Book("The Hobbit", "J.R.R. Tolkien", 1937, 310)
 83 |     };
 84 |     std::cout << "Initial size: " << collection.size() << '\n';
 85 |     collection.push_back(Book("Dune", "Frank Herbert", 1965, 412));
 86 |     collection.push_back(Book("Foundation", "Isaac Asimov", 1951, 255));
 87 |     std::cout << "After two additions: " << collection.size() << '\n';
 88 |
 89 |     collection.pop_back();
 90 |     std::cout << "After pop_back(): " << collection.size() << '\n';
 91 |     collection.erase(collection.begin() + 1);
 92 |     std::cout << "After erasing index 1:\n";
 93 |     print_books(collection);
 94 |
 95 |     collection.resize(5, Book("Unknown", "Unknown", 2000, 100));
 96 |     std::cout << "After resize(5): " << collection.size() << '\n';
 97 |     print_books(collection);
 98 |     // resize(n) требует конструктор Book() даже когда в этом вызове
 99 |     // вектор только уменьшается; удаляем хвост через erase, не ослабляя
100 |     // инварианты Book ради искусственного значения по умолчанию.
101 |     collection.erase(collection.begin() + 2, collection.end());
102 |     std::cout << "After shrinking to 2 elements: " << collection.size() << '\n';
103 |     print_books(collection);
104 |
105 |     std::cout << "\n=== Library ===\n";
106 |     Library library;
107 |     library.add(Book("War and Peace", "Leo Tolstoy", 1869, 1225));
108 |     library.add(Book("1984", "George Orwell", 1949, 328));
109 |     library.add(Book("The Hobbit", "J.R.R. Tolkien", 1937, 310));
110 |     library.add(Book("Dune", "Frank Herbert", 1965, 412));
111 |     std::cout << "Library contents:\n" << library << '\n';
112 |
113 |     library.remove(1);
114 |     std::cout << "After removing index 1:\n" << library << '\n';
115 |     std::cout << "Library size: " << library.size() << '\n';
116 |     return 0;
117 | }
```

</details>
<a id="section-5"></a>

## 5. C-массив: что теряется при передаче в функцию

```cpp
Book books[5] = { /* пять корректных книг */ };
// sizeof(books) / sizeof(books[0]) равно 5 в месте объявления
```

Но в параметре функции запись `const Book books[]` означает указатель на первый Book. Внутри такой функции sizeof(books) даст размер указателя, а не всего исходного массива. Число элементов автоматически не передаётся.

Сама память массива при этом не превращается в динамическую: меняется представление аргумента, а не размещение объектов. Массив локальный, функция получает доступ к существующим элементам. Пара `pointer + size` обязана быть согласованной; слишком большой size приведёт к чтению за пределами массива.

Можно сохранить длину с помощью ссылки на массив `const Book (&books)[5]`, шаблона по N или std::array. В C++20 также есть std::span как невладеющее представление диапазона. Исходная работа собирается в C++17 и span не использует.

За границами массива нет гарантированного исключения. Неопределённое поведение означает отсутствие обещаний языка: программа может выглядеть рабочей, портить данные или завершаться. Результат одного запуска не доказывает допустимость индекса.

<a id="section-6"></a>

## 6. Устройство std::vector под капотом

### size и capacity — разные числа

```text
пример: size=3, capacity=5

[ Book A ][ Book B ][ Book C ][ свободное место ][ свободное место ]
  0         1         2
```

Свободное место — память под будущие элементы, а не два уже существующих «пустых Book». Вектор может быть пустым и иметь резерв; для этого Book не обязан иметь конструктор по умолчанию.

Распространённая реализация контейнера хранит сведения о начале буфера, конце живых элементов и конце выделенной памяти. Стандарт задаёт поведение, но не требует ровно трёх указателей и конкретного размера объекта vector. Сам объект vector может быть локальной переменной; буфер элементов управляется через allocator. Поэтому формулировка «vector целиком лежит в куче» неточна.

Book расположены подряд: адрес следующего элемента отличается на sizeof(Book). Но строки внутри Book могут хранить длинный текст в отдельных выделениях. Непрерывность Book не означает, что все символы всех названий тоже находятся в одном непрерывном блоке.

### Добавление без перераспределения

Если size<capacity, в конце буфера конструируется новый Book, число живых элементов увеличивается. Уже существующие элементы не требуется переносить. Старый end() меняется; ссылки на прежние элементы остаются пригодны, если перераспределения не было.

### Добавление с перераспределением

Если места нет, контейнер выделяет больший буфер, строит в нём элементы из прежних значений, освобождает старое размещение после успешного переноса и завершает добавление. Детальный порядок отдельных шагов зависит от реализации и гарантий исключений. Нельзя продолжать использовать указатели, ссылки и итераторы на старые элементы после перераспределения.

Для старых элементов возможны перемещения или копии: реализация учитывает свойства типа, включая доступность копирования и noexcept-перемещения. `std::move` — разрешение выбрать перемещающий путь, а не универсальная гарантия бесплатной операции.

### Почему push_back амортизированно O(1)

Одна дорогая вставка может переместить n элементов, то есть стоить O(n). Но резерв обычно увеличивается геометрически. Для иллюстрации допустим удвоение:

```text
переносы при росте: 1 + 2 + 4 + ... + 2^k < 2·2^k
```

При n последовательных добавлениях сумма переносов пропорциональна n. Вместе с самими n вставками суммарно O(n), в среднем на вставку O(1). Это **амортизированная**, а не вероятностная оценка. Фактический множитель роста стандартом не закреплён: утверждать, что любой vector всегда удваивается, нельзя.

### reserve и resize

```cpp
books.reserve(100); // место минимум под 100, size не меняется
books.resize(100, sample); // живых элементов становится 100
```

reserve не создаёт недостающие книги и не разрешает обратиться к books[99], если size ещё меньше 100. resize при увеличении должен создать реальные элементы; в нашем случае указан готовый валидный образец.

Для обычного `resize(n)` тип должен поддерживать требуемое конструирование новых элементов. У Book нет Book(), поэтому нельзя рассчитывать, что `resize(2)` скомпилируется только на том основании, что текущий конкретный вектор больше двух. В этой работе для уменьшения используется erase диапазона — ему не нужно конструировать новые Book.

### Удаление и сдвиг

Для `[A,B,C,D]`, erase(begin()+1) оставляет `[A,C,D]`: хвост сдвигается к началу, уничтожается лишний последний элемент, size становится 3. Capacity обычно сохраняется и erase не обещает уменьшения выделенного буфера.

Для удаления последнего элемента pop_back не требуется сдвигать хвост. Но вызывать его у пустого vector в используемом C++17 недопустимо.

| Операция | Время по числу элементов | Что с прежними ссылками/итераторами |
|---|---|---|
| size(), operator[], at() | O(1) | Чтение само по себе их не меняет |
| push_back без роста буфера | Амортизированно O(1), само добавление без переноса хвоста | Старый end недействителен, прежние элементы сохраняются |
| push_back с перераспределением | O(n) | Все прежние ссылки, указатели и итераторы недействительны |
| erase в середине | O(n) | На удалённую позицию и после неё недействительны |
| pop_back | O(1) | На удалённый элемент и старый end недействительны |
| reserve с перераспределением | O(n) | Все прежние адреса элементов недействительны |

Стоимость конструирования, копирования и уничтожения самого Book также учитывается в реальной работе; запись O(n) обычно считает элементарные операции над элементами.

<a id="section-7"></a>

## 7. std::array и std::vector: критерий выбора

Если известно, что всегда ровно пять книг, std::array делает это частью типа и не требует отдельного динамического буфера элементов. Если количество зависит от пользователя и растёт, std::vector естественнее. std::array не «всегда быстрее» и vector не «всегда лучше»: выбирать нужно по контракту размера и характеру операций.

Сам std::array не обязан размещаться «в стеке»: его элементы встроены в объект контейнера, а этот объект может быть локальным, членом другого объекта или динамически созданным. Аналогично C-массив может иметь разные длительности хранения.

<a id="section-8"></a>

## 8. Принципы и паттерны

- **RAII:** vector, array и string управляют временем жизни своих элементов; ручной цикл delete для Book не нужен.
- **Rule of Zero:** Book и Library не определяют вручную копирование, перемещение и разрушение — члены уже умеют корректно управлять ресурсами.
- **Композиция:** Library имеет vector<Book>, а не наследуется от vector. Это отношение «содержит», а не «является контейнером с любыми разрешёнными операциями».
- **Инкапсуляция:** интерфейс библиотеки скрывает container, поля книги private.
- **SRP на учебном уровне:** Book представляет книгу, Library управляет набором, average_pages вычисляет статистику отдельно. Потоковое форматирование остаётся удобной дополнительной функцией представления.
- **Идиома range-for:** позволяет не управлять индексом, когда нужен каждый элемент. const& избегает копии.

Library можно назвать предметной оболочкой над контейнером. Это не полноценный Repository с хранением в базе данных и транзакциями и не обязательный GoF Facade: громкое имя не добавляет поведения, которого в коде нет.

<a id="section-9"></a>

## 9. Проверки и вопросы для защиты

`tests.cpp` отдельно проверяет Book, количество элементов C-массива, std::array::size/at, расширение и erase vector, Library::add/size/вывод/remove и игнорирование неверных индексов. Общий тестовый счётчик печатает PASS/FAIL и возвращает ненулевой код при ошибке. Проверки average_pages находятся в демонстрации как вывод результата, а не как отдельное полное покрытие всех переполнений.

**Где Book() нужен, а где нет?** Для пустого vector не нужен; для создания новых элементов без образца — нужен соответствующий способ конструирования. Для массива из пяти Book нужны пять корректных инициализаций.

**Почему нельзя использовать capacity как число книг?** Часть зарезервированной памяти ещё не содержит живых объектов.

**Какой размер после 3→+2→pop→erase→resize(5)→erase хвоста с 2?** 3→5→4→3→5→2.

**Почему remove проверяет id<0 раньше cast?** Отрицательное число, преобразованное к беззнаковому, становится большим положительным; проверка до преобразования сохраняет ясный смысл.

**Почему сначала static_cast<double>, потом деление?** Чтобы не потерять дробную часть на этапе целочисленной арифметики.

**Копирует ли Library::add(const Book&) объект?** Внутри push_back копирует готовую книгу в принадлежащую библиотеке последовательность; сама передача аргумента по ссылке не создаёт параметр-копию.

**Что лучше — reserve или resize?** Для подготовки места без добавления книг reserve; для изменения числа существующих книг resize с допустимым способом их создания.

**Является ли индекс идентификатором?** Нет, после удаления и сортировки индексы сдвигаются. Постоянный ID потребовал бы отдельного поля и другого контракта.

<a id="section-10"></a>

## 10. Сборка

```bash
g++ -std=c++17 -Wall -Wextra -pedantic Book.cpp library.cpp main.cpp -o practice_demo
./practice_demo
g++ -std=c++17 -Wall -Wextra -pedantic Book.cpp library.cpp tests.cpp -o practice_tests
./practice_tests
```

Справка по гарантиям контейнера, сложности и инвалидированию: [cppreference: std::vector](https://en.cppreference.com/w/cpp/container/vector.html). Схемы буфера и удвоения выше — объяснительные модели; конкретный рост и внутренние поля контейнера стандартом не фиксируются.

<a id="section-11"></a>

## Приложение: разбор тестового файла и автоматической проверки

### `tests.cpp`

[Открыть исходник](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/a21727564484633655dfaa125e6d49586adff19d/tests.cpp).

| Строки | Что происходит и зачем |
|---|---|
| [1–10](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/a21727564484633655dfaa125e6d49586adff19d/tests.cpp#L1) | Заголовки всех трёх контейнеров, потока и предметных типов. |
| [12–29](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/a21727564484633655dfaa125e6d49586adff19d/tests.cpp#L12) | Локальные failures/check и шаблон проверки invalid_argument. |
| [31–41](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/a21727564484633655dfaa125e6d49586adff19d/tests.cpp#L31) | Корректные книги, формат description, отказ пустому названию и нулевым страницам. |
| [43–56](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/a21727564484633655dfaa125e6d49586adff19d/tests.cpp#L43) | Число элементов C-массива, std::array::size/at и исключение неверного индекса. |
| [58–63](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/a21727564484633655dfaa125e6d49586adff19d/tests.cpp#L58) | Рост vector и удаление конкретного элемента. |
| [65–73](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/a21727564484633655dfaa125e6d49586adff19d/tests.cpp#L65) | Library::add/size и точный формат потокового вывода. |
| [75–83](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/a21727564484633655dfaa125e6d49586adff19d/tests.cpp#L75) | Удаление по индексу, игнорирование неверных индексов, удаление последней книги. |
| [85–91](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/a21727564484633655dfaa125e6d49586adff19d/tests.cpp#L85) | Итог проверки и код завершения. |

<details>
<summary>Полный исходник с номерами строк</summary>

```text
  1 | #include <array>
  2 | #include <iostream>
  3 | #include <sstream>
  4 | #include <stdexcept>
  5 | #include <string>
  6 | #include <vector>
  7 |
  8 | #include "Book.h"
  9 | #include "library.h"
 10 |
 11 | namespace {
 12 | int failures = 0;
 13 |
 14 | void check(bool condition, const std::string& name) {
 15 |     std::cout << (condition ? "[PASS] " : "[FAIL] ") << name << '\n';
 16 |     if (!condition) {
 17 |         ++failures;
 18 |     }
 19 | }
 20 |
 21 | template <typename Function>
 22 | bool throwsInvalidArgument(Function action) {
 23 |     try {
 24 |         action();
 25 |     } catch (const std::invalid_argument&) {
 26 |         return true;
 27 |     }
 28 |     return false;
 29 | }
 30 | } // namespace
 31 |
 32 | int main() {
 33 |     const Book first("1984", "George Orwell", 1949, 328);
 34 |     const Book second("Dune", "Frank Herbert", 1965, 412);
 35 |
 36 |     check(first.description() == "1984 by George Orwell (1949, 328 pages)",
 37 |           "Book description includes its fields");
 38 |     check(throwsInvalidArgument([] { Book("", "Author", 2000, 100); }),
 39 |           "Book rejects an empty title");
 40 |     check(throwsInvalidArgument([] { Book("Title", "Author", 2000, 0); }),
 41 |           "Book rejects a non-positive page count");
 42 |
 43 |     Book c_array[] = {first, second};
 44 |     check(sizeof(c_array) / sizeof(c_array[0]) == 2,
 45 |           "C-style array has the expected number of elements");
 46 |
 47 |     const std::array<Book, 2> fixed_array = {first, second};
 48 |     check(fixed_array.size() == 2 && fixed_array.at(1).title() == "Dune",
 49 |           "std::array exposes its size and checked access");
 50 |     bool out_of_range_thrown = false;
 51 |     try {
 52 |         (void)fixed_array.at(2);
 53 |     } catch (const std::out_of_range&) {
 54 |         out_of_range_thrown = true;
 55 |     }
 56 |     check(out_of_range_thrown, "std::array::at rejects an invalid index");
 57 |
 58 |     std::vector<Book> dynamic_array = {first, second};
 59 |     dynamic_array.push_back(Book("The Hobbit", "J.R.R. Tolkien", 1937, 310));
 60 |     check(dynamic_array.size() == 3, "std::vector grows when a book is added");
 61 |     dynamic_array.erase(dynamic_array.begin() + 1);
 62 |     check(dynamic_array.size() == 2 && dynamic_array[1].title() == "The Hobbit",
 63 |           "std::vector erases the requested element");
 64 |
 65 |     Library library;
 66 |     library.add(first);
 67 |     library.add(second);
 68 |     check(library.size() == 2, "Library adds books and reports its size");
 69 |
 70 |     std::ostringstream output;
 71 |     output << library;
 72 |     check(output.str() == first.description() + "\n" + second.description(),
 73 |           "Library output places each book on a separate line");
 74 |
 75 |     library.remove(1);
 76 |     check(library.size() == 1, "Library removes a book by index");
 77 |     library.remove(-1);
 78 |     library.remove(10);
 79 |     check(library.size() == 1 && library.size() > 0,
 80 |           "Library ignores negative and out-of-range indexes");
 81 |
 82 |     library.remove(0);
 83 |     check(library.size() == 0, "Library can remove its last book");
 84 |
 85 |     if (failures == 0) {
 86 |         std::cout << "All tests passed.\n";
 87 |     } else {
 88 |         std::cout << failures << " test(s) failed.\n";
 89 |     }
 90 |     return failures == 0 ? 0 : 1;
 91 | }
```

</details>

### `.github/workflows/practice-eight.yml`

[Открыть исходник](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/a21727564484633655dfaa125e6d49586adff19d/.github/workflows/practice-eight.yml).

| Строки | Что происходит и зачем |
|---|---|
| [1–8](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/a21727564484633655dfaa125e6d49586adff19d/.github/workflows/practice-eight.yml#L1) | Имя workflow и события: push/PR ограничены этой веткой, workflow_dispatch позволяет ручной запуск. |
| [10–14](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/a21727564484633655dfaa125e6d49586adff19d/.github/workflows/practice-eight.yml#L10) | Job работает на ubuntu-latest; checkout скачивает состояние проверяемого коммита. |
| [15–18](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/a21727564484633655dfaa125e6d49586adff19d/.github/workflows/practice-eight.yml#L15) | Сначала собирается демонстрационная программа и показывается её вывод. |
| [19–20](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/a21727564484633655dfaa125e6d49586adff19d/.github/workflows/practice-eight.yml#L19) | Тесты собираются отдельно, чтобы в исполняемом файле был только один main. |
| [21–26](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/a21727564484633655dfaa125e6d49586adff19d/.github/workflows/practice-eight.yml#L21) | Bash pipefail сохраняет ошибку тестов в конвейере с tee; вывод пишется в файл и проверяется итоговая строка успеха. |

<details>
<summary>Полный исходник с номерами строк</summary>

```text
  1 | name: Practice eight
  2 |
  3 | on:
  4 |   push:
  5 |     branches: [Practice_eight]
  6 |   pull_request:
  7 |     branches: [Practice_eight]
  8 |   workflow_dispatch:
  9 |
 10 | jobs:
 11 |   build-test-and-demo:
 12 |     runs-on: ubuntu-latest
 13 |     steps:
 14 |       - uses: actions/checkout@v4
 15 |       - name: Build demonstration
 16 |         run: g++ -std=c++17 -Wall -Wextra -pedantic Book.cpp library.cpp main.cpp -o practice_demo
 17 |       - name: Show demonstration output
 18 |         run: ./practice_demo
 19 |       - name: Build tests
 20 |         run: g++ -std=c++17 -Wall -Wextra -pedantic Book.cpp library.cpp tests.cpp -o practice_tests
 21 |       - name: Run tests and show results
 22 |         shell: bash
 23 |         run: |
 24 |           set -o pipefail
 25 |           ./practice_tests | tee test-output.txt
 26 |           grep -Fq "All tests passed." test-output.txt
```

</details>
