# Практическая №9: подробный разбор — итераторы, алгоритмы STL, функторы и лямбды

Это учебный разбор **существующей реализации** из ветки [`Practice_nine`](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/tree/Practice_nine). Исходный код не изменён. Указанные номера строк относятся к коммиту [`8732e2b`](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/tree/8732e2b958bb76a9827750d98685b2a03a9f7681); при будущих изменениях ориентируйтесь также на имена функций.

Как читать: сначала общая идея и формулы, затем таблицы разбора по строкам и раскрываемые листинги, после них — поведение во время исполнения, принципы проектирования, ограничения и вопросы для защиты. Примеры улучшений помечены отдельно и не выдаются за уже реализованный код. Общие сведения о синтаксисе, памяти и сборке: [справочник C++](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/main/CPP_REFERENCE.md).

## Содержание

- [1. Как связаны контейнер, итератор, алгоритм и условие](#section-1)
- [2. Полуоткрытый диапазон [begin,end)](#section-2)
- [3. Разбор исходников по строкам](#section-3)
- [4. Что такое функтор и как лямбда связана с классом](#section-4)
- [5. Как работает сортировка и что она требует](#section-5)
- [6. Трассировка результатов на шести книгах](#section-6)
- [7. Поиски: что делает каждый алгоритм](#section-7)
- [8. Erase-remove под капотом](#section-8)
- [9. Копии, возвраты и доступность](#section-9)
- [10. Стоимость операций](#section-10)
- [11. Принципы и паттерны](#section-11)
- [12. Устройство 52 проверок](#section-12)
- [13. Вопросы для защиты](#section-13)
- [14. Сборка](#section-14)
- [Приложение: разбор тестового файла и автоматической проверки](#section-15)

<a id="section-1"></a>

## 1. Как связаны контейнер, итератор, алгоритм и условие

```text
std::vector<Book>  хранит объекты и владеет их временем жизни
итераторы         обозначают позиции и диапазон объектов
алгоритм STL      определяет способ обхода/перестановки/поиска
предикат          отвечает на конкретный вопрос о книге
компаратор        отвечает, должна ли a стоять раньше b
```

Например, sort знает, как упорядочить диапазон, но не знает, что такое «раньше» для книги. CompareByPages сообщает, что сравнивать нужно pages(). Поэтому алгоритм можно повторно использовать для множества типов, не переписывая саму сортировку.

В Library остаётся `std::vector<Book>`. Ветку построили на №8, сохранив add/remove/size и проверку Book: непустые title/author, год 1450–2025, pages>0. Для новой задачи добавлены доступность и методы выдачи/возврата. Это по-прежнему контейнер значений, не массив полиморфных Book*.

<a id="section-2"></a>

## 2. Полуоткрытый диапазон [begin,end)

```text
элементы:       A       B       C
позиции:      begin             end
индексы:        0       1       2   3 (после последнего)
диапазон:    [---------------------)
```

end() — не последний элемент, а позиция после него. Разыменовать end() нельзя. У пустого контейнера begin()==end(), поэтому условие цикла сразу ложно. Временная сложность такого обхода O(n).

Для reverse_iterator rbegin() соответствует последнему элементу, rend() обозначает конец обратного обхода. Увеличение обратного итератора `++it` продвигает его к предыдущему элементу обычного порядка. Сам vector от этого не меняется.

У стандартного reverse_iterator есть base(): для rbegin() это end(), а не итератор последнего элемента. Это объясняет устройство адаптера, хотя base() в исходнике не используется.

<a id="section-3"></a>

## 3. Разбор исходников по строкам

### `book.h`

[Открыть исходник](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/8732e2b958bb76a9827750d98685b2a03a9f7681/book.h).

| Строки | Что происходит и зачем |
|---|---|
| [1–8](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/8732e2b958bb76a9827750d98685b2a03a9f7681/book.h#L1) | Объявление Book, четыре обязательных параметра; наследования и virtual здесь нет. |
| [10–17](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/8732e2b958bb76a9827750d98685b2a03a9f7681/book.h#L10) | Const-геттеры, описание, доступность и изменяющие статус операции. getInfo() из №1 не входит в этот интерфейс. |
| [19–25](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/8732e2b958bb76a9827750d98685b2a03a9f7681/book.h#L19) | Закрытые поля включают is_available_=true, поэтому новая книга доступна. |
| [27–29](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/8732e2b958bb76a9827750d98685b2a03a9f7681/book.h#L27) | Свободная compareByYear объявлена вне класса: ей достаточно публичных year(). |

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
 15 |     bool isAvailable() const;
 16 |     void checkout();
 17 |     void returnBook();
 18 |
 19 | private:
 20 |     std::string title_;
 21 |     std::string author_;
 22 |     int year_;
 23 |     int pages_;
 24 |     bool is_available_ = true;
 25 | };
 26 |
 27 | bool compareByYear(const Book& a, const Book& b);
 28 |
 29 | #endif // BOOK_H
```

</details>

### `book.cpp`

[Открыть исходник](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/8732e2b958bb76a9827750d98685b2a03a9f7681/book.cpp).

| Строки | Что происходит и зачем |
|---|---|
| [1–17](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/8732e2b958bb76a9827750d98685b2a03a9f7681/book.cpp#L1) | Конструктор №8 с перемещением строк и проверкой инвариантов; верхняя граница 2025 фиксирована. |
| [19–38](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/8732e2b958bb76a9827750d98685b2a03a9f7681/book.cpp#L19) | Геттеры и description со страницами. Строки возвращаются по const-ссылке, описание — по значению. |
| [40–50](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/8732e2b958bb76a9827750d98685b2a03a9f7681/book.cpp#L40) | isAvailable читает bool, checkout присваивает false, returnBook — true. Повторные вызовы идемпотентны. |
| [52–54](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/8732e2b958bb76a9827750d98685b2a03a9f7681/book.cpp#L52) | Свободный компаратор сравнивает только годы через <, не меняет книги. |

<details>
<summary>Полный исходник с номерами строк</summary>

```text
  1 | #include "book.h"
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
 39 |
 40 | bool Book::isAvailable() const {
 41 |     return is_available_;
 42 | }
 43 |
 44 | void Book::checkout() {
 45 |     is_available_ = false;
 46 | }
 47 |
 48 | void Book::returnBook() {
 49 |     is_available_ = true;
 50 | }
 51 |
 52 | bool compareByYear(const Book& a, const Book& b) {
 53 |     return a.year() < b.year();
 54 | }
```

</details>

### `book_comparators.h`

[Открыть исходник](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/8732e2b958bb76a9827750d98685b2a03a9f7681/book_comparators.h).

| Строки | Что происходит и зачем |
|---|---|
| [1–4](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/8732e2b958bb76a9827750d98685b2a03a9f7681/book_comparators.h#L1) | Защита заголовка; Book подключён для обращения к его методам. |
| [6–11](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/8732e2b958bb76a9827750d98685b2a03a9f7681/book_comparators.h#L6) | CompareByPages — тип без собственного состояния, его const operator() сравнивает страницы. Определение внутри класса неявно inline. |
| [13–15](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/8732e2b958bb76a9827750d98685b2a03a9f7681/book_comparators.h#L13) | CompareByYear сохраняет выбранное направление через explicit-конструктор. Explicit исключает неявное преобразование bool в компаратор. |
| [17–19](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/8732e2b958bb76a9827750d98685b2a03a9f7681/book_comparators.h#L17) | При ascending_ используется <, иначе >. Равные годы дают false в обоих направлениях. |
| [21–25](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/8732e2b958bb76a9827750d98685b2a03a9f7681/book_comparators.h#L21) | Private bool — состояние функтора; алгоритм может копировать объект и сохранять это направление. |

<details>
<summary>Полный исходник с номерами строк</summary>

```text
  1 | #ifndef BOOK_COMPARATORS_H
  2 | #define BOOK_COMPARATORS_H
  3 |
  4 | #include "book.h"
  5 |
  6 | class CompareByPages {
  7 | public:
  8 |     bool operator()(const Book& a, const Book& b) const {
  9 |         return a.pages() < b.pages();
 10 |     }
 11 | };
 12 |
 13 | class CompareByYear {
 14 | public:
 15 |     explicit CompareByYear(bool ascending) : ascending_(ascending) {}
 16 |
 17 |     bool operator()(const Book& a, const Book& b) const {
 18 |         return ascending_ ? a.year() < b.year() : a.year() > b.year();
 19 |     }
 20 |
 21 | private:
 22 |     bool ascending_;
 23 | };
 24 |
 25 | #endif
```

</details>

### `library.h`

[Открыть исходник](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/8732e2b958bb76a9827750d98685b2a03a9f7681/library.h).

| Строки | Что происходит и зачем |
|---|---|
| [1–8](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/8732e2b958bb76a9827750d98685b2a03a9f7681/library.h#L1) | Заголовки размера, потоков, vector и Book. Используется стандарт C++17. |
| [10–18](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/8732e2b958bb76a9827750d98685b2a03a9f7681/library.h#L10) | Основные операции, обратный вывод и first(). First возвращает Book по значению, а не ссылку во внутренний буфер. |
| [20–22](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/8732e2b958bb76a9827750d98685b2a03a9f7681/library.h#L20) | Направление sortByYear по умолчанию true указано в объявлении; sortByPages и sortByTitle фиксируют свои критерии. |
| [24–29](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/8732e2b958bb76a9827750d98685b2a03a9f7681/library.h#L24) | Поиски и подсчёт const. Фильтры возвращают новые Library, методы удаления меняют текущий экземпляр. |
| [31](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/8732e2b958bb76a9827750d98685b2a03a9f7681/library.h#L31) | Friend-оператор печатает через private books_. Он возвращает ostream& для цепочки. |
| [33–39](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/8732e2b958bb76a9827750d98685b2a03a9f7681/library.h#L33) | Контейнер скрыт. Копирование Library по умолчанию копирует vector и его книги, а не разделяет один общий массив. |

<details>
<summary>Полный исходник с номерами строк</summary>

```text
  1 | #ifndef LIBRARY_H
  2 | #define LIBRARY_H
  3 |
  4 | #include <cstddef>
  5 | #include <iosfwd>
  6 | #include <vector>
  7 |
  8 | #include "book.h"
  9 |
 10 | class Library {
 11 | public:
 12 |     Library() = default;
 13 |
 14 |     void add(const Book& book);
 15 |     void remove(int id);
 16 |     std::size_t size() const;
 17 |     void printReverse(std::ostream& os) const;
 18 |     Book first() const;
 19 |
 20 |     void sortByYear(bool ascending = true);
 21 |     void sortByPages();
 22 |     void sortByTitle();
 23 |
 24 |     int findByTitle(const std::string& title) const;
 25 |     Library findByAuthor(const std::string& author) const;
 26 |     Library findByYearRange(int from, int to) const;
 27 |     std::size_t countAvailable() const;
 28 |     void removeByAuthor(const std::string& author);
 29 |     void removeUnavailable();
 30 |
 31 |     friend std::ostream& operator<<(std::ostream& os, const Library& library);
 32 |
 33 | private:
 34 |     // vector растёт по мере добавления и хранит только существующие книги;
 35 |     // массивы фиксированного размера тратят место или ограничивают вместимость.
 36 |     std::vector<Book> books_;
 37 | };
 38 |
 39 | #endif // LIBRARY_H
```

</details>

### `library.cpp`

[Открыть исходник](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/8732e2b958bb76a9827750d98685b2a03a9f7681/library.cpp).

| Строки | Что происходит и зачем |
|---|---|
| [1–7](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/8732e2b958bb76a9827750d98685b2a03a9f7681/library.cpp#L1) | algorithm даёт sort/find_if/copy_if/count_if/remove_if, iterator — distance/back_inserter, stdexcept — out_of_range. |
| [9–11](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/8732e2b958bb76a9827750d98685b2a03a9f7681/library.cpp#L9) | Добавление копирует готовую Book в принадлежащий Library vector. |
| [13–18](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/8732e2b958bb76a9827750d98685b2a03a9f7681/library.cpp#L13) | Наследованное удаление по индексу проверяет границы до erase. |
| [20–22](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/8732e2b958bb76a9827750d98685b2a03a9f7681/library.cpp#L20) | size() возвращает число живых книг. |
| [24–30](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/8732e2b958bb76a9827750d98685b2a03a9f7681/library.cpp#L24) | Прямой вывод через begin/end: auto выводит тип const-итератора, потому что library const; it->description читает текущую книгу. |
| [32–37](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/8732e2b958bb76a9827750d98685b2a03a9f7681/library.cpp#L32) | Обратный вывод через rbegin/rend. Перевод строки добавлен только между книгами. |
| [39–44](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/8732e2b958bb76a9827750d98685b2a03a9f7681/library.cpp#L39) | Пустота проверяется до разыменования begin. Возвращается копия первой книги; пустая библиотека даёт out_of_range. |
| [46–50](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/8732e2b958bb76a9827750d98685b2a03a9f7681/library.cpp#L46) | Итоговая сортировка по году использует лямбду с копией ascending. Сам vector переставляется на месте. |
| [52–54](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/8732e2b958bb76a9827750d98685b2a03a9f7681/library.cpp#L52) | Объект CompareByPages{} определяет критерий сортировки по страницам. |
| [56–60](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/8732e2b958bb76a9827750d98685b2a03a9f7681/library.cpp#L56) | Лямбда без захвата сравнивает названия лексикографически через std::string::operator<. |
| [62–66](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/8732e2b958bb76a9827750d98685b2a03a9f7681/library.cpp#L62) | find_if ищет первое точное совпадение title; если найден конец, возвращается -1, иначе distance даёт индекс. |
| [68–78](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/8732e2b958bb76a9827750d98685b2a03a9f7681/library.cpp#L68) | Поиск автора повторяется с текущего итератора. Найденная книга копируется в result, ++it исключает повтор той же находки. |
| [80–87](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/8732e2b958bb76a9827750d98685b2a03a9f7681/library.cpp#L80) | copy_if пишет через back_inserter в новый vector. Предикат захватывает from и to по значению и включает обе границы. |
| [89–92](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/8732e2b958bb76a9827750d98685b2a03a9f7681/library.cpp#L89) | count_if считает книги с true от isAvailable(), результат приводится к size_t. |
| [94–98](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/8732e2b958bb76a9827750d98685b2a03a9f7681/library.cpp#L94) | remove_if отбирает к удалению автора, erase сокращает реальный размер vector. |
| [100–104](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/8732e2b958bb76a9827750d98685b2a03a9f7681/library.cpp#L100) | Та же идиома удаляет все книги с !isAvailable. Если совпадений нет, erase получает пустой диапазон. |

<details>
<summary>Полный исходник с номерами строк</summary>

```text
  1 | #include "library.h"
  2 | #include "book_comparators.h"
  3 |
  4 | #include <algorithm>
  5 | #include <iterator>
  6 | #include <ostream>
  7 | #include <stdexcept>
  8 |
  9 | void Library::add(const Book& book) {
 10 |     books_.push_back(book);
 11 | }
 12 |
 13 | void Library::remove(int id) {
 14 |     if (id < 0 || static_cast<std::size_t>(id) >= books_.size()) {
 15 |         return;
 16 |     }
 17 |     books_.erase(books_.begin() + id);
 18 | }
 19 |
 20 | std::size_t Library::size() const {
 21 |     return books_.size();
 22 | }
 23 |
 24 | std::ostream& operator<<(std::ostream& os, const Library& library) {
 25 |     for (auto it = library.books_.begin(); it != library.books_.end(); ++it) {
 26 |         if (it != library.books_.begin()) os << '\n';
 27 |         os << it->description();
 28 |     }
 29 |     return os;
 30 | }
 31 |
 32 | void Library::printReverse(std::ostream& os) const {
 33 |     for (auto it = books_.rbegin(); it != books_.rend(); ++it) {
 34 |         if (it != books_.rbegin()) os << '\n';
 35 |         os << it->description();
 36 |     }
 37 | }
 38 |
 39 | Book Library::first() const {
 40 |     if (books_.empty()) {
 41 |         throw std::out_of_range("Cannot get the first book of an empty library");
 42 |     }
 43 |     return *books_.begin();
 44 | }
 45 |
 46 | void Library::sortByYear(bool ascending) {
 47 |     std::sort(books_.begin(), books_.end(), [ascending](const Book& a, const Book& b) {
 48 |         return ascending ? a.year() < b.year() : a.year() > b.year();
 49 |     });
 50 | }
 51 |
 52 | void Library::sortByPages() {
 53 |     std::sort(books_.begin(), books_.end(), CompareByPages{});
 54 | }
 55 |
 56 | void Library::sortByTitle() {
 57 |     std::sort(books_.begin(), books_.end(), [](const Book& a, const Book& b) {
 58 |         return a.title() < b.title();
 59 |     });
 60 | }
 61 |
 62 | int Library::findByTitle(const std::string& title) const {
 63 |     const auto it = std::find_if(books_.begin(), books_.end(),
 64 |                                [&title](const Book& book) { return book.title() == title; });
 65 |     return it == books_.end() ? -1 : static_cast<int>(std::distance(books_.begin(), it));
 66 | }
 67 |
 68 | Library Library::findByAuthor(const std::string& author) const {
 69 |     Library result;
 70 |     auto it = books_.begin();
 71 |     while ((it = std::find_if(it, books_.end(), [&author](const Book& book) {
 72 |         return book.author() == author;
 73 |     })) != books_.end()) {
 74 |         result.add(*it);
 75 |         ++it;
 76 |     }
 77 |     return result;
 78 | }
 79 |
 80 | Library Library::findByYearRange(int from, int to) const {
 81 |     Library result;
 82 |     std::copy_if(books_.begin(), books_.end(), std::back_inserter(result.books_),
 83 |                  [from, to](const Book& book) {
 84 |                      return book.year() >= from && book.year() <= to;
 85 |                  });
 86 |     return result;
 87 | }
 88 |
 89 | std::size_t Library::countAvailable() const {
 90 |     return static_cast<std::size_t>(std::count_if(books_.begin(), books_.end(),
 91 |         [](const Book& book) { return book.isAvailable(); }));
 92 | }
 93 |
 94 | void Library::removeByAuthor(const std::string& author) {
 95 |     const auto it = std::remove_if(books_.begin(), books_.end(),
 96 |                                   [&author](const Book& book) { return book.author() == author; });
 97 |     books_.erase(it, books_.end());
 98 | }
 99 |
100 | void Library::removeUnavailable() {
101 |     const auto it = std::remove_if(books_.begin(), books_.end(),
102 |                                  [](const Book& book) { return !book.isAvailable(); });
103 |     books_.erase(it, books_.end());
104 | }
```

</details>

### `main.cpp`

[Открыть исходник](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/8732e2b958bb76a9827750d98685b2a03a9f7681/main.cpp).

| Строки | Что происходит и зачем |
|---|---|
| [1–8](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/8732e2b958bb76a9827750d98685b2a03a9f7681/main.cpp#L1) | Подключены библиотека, компараторы, STL и исключения. |
| [10–18](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/8732e2b958bb76a9827750d98685b2a03a9f7681/main.cpp#L10) | Внешний try и шесть исходных книг из задания. |
| [20–28](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/8732e2b958bb76a9827750d98685b2a03a9f7681/main.cpp#L20) | Прямой и обратный вывод, first(), отдельная обработка пустой библиотеки. |
| [30–39](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/8732e2b958bb76a9827750d98685b2a03a9f7681/main.cpp#L30) | Отдельный маленький vector показывает свободную compareByYear и функтор CompareByYear в обоих направлениях. |
| [41–50](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/8732e2b958bb76a9827750d98685b2a03a9f7681/main.cpp#L41) | На Library последовательно показаны все итоговые сортировки, включая оба направления года. |
| [52–55](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/8732e2b958bb76a9827750d98685b2a03a9f7681/main.cpp#L52) | Поиск 1984, отсутствующей книги, книг Orwell и диапазона 1900–1950. |
| [56–60](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/8732e2b958bb76a9827750d98685b2a03a9f7681/main.cpp#L56) | Выданная книга сначала меняет статус, затем копируется в Library. Всего 7, доступно 6. |
| [61–66](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/8732e2b958bb76a9827750d98685b2a03a9f7681/main.cpp#L61) | Удаление двух книг Orwell оставляет 5; удаление выданной книги — 4; несуществующий автор размер не меняет. |
| [67–72](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/8732e2b958bb76a9827750d98685b2a03a9f7681/main.cpp#L67) | Неожиданное std::exception выводится в cerr и даёт код 1; успешный запуск возвращает 0. |

<details>
<summary>Полный исходник с номерами строк</summary>

```text
  1 | #include "library.h"
  2 | #include "book_comparators.h"
  3 |
  4 | #include <algorithm>
  5 | #include <exception>
  6 | #include <iostream>
  7 | #include <stdexcept>
  8 | #include <vector>
  9 |
 10 | int main() {
 11 |     try {
 12 |         Library lib;
 13 |         lib.add(Book("Dune", "Frank Herbert", 1965, 412));
 14 |         lib.add(Book("1984", "George Orwell", 1949, 328));
 15 |         lib.add(Book("War and Peace", "Leo Tolstoy", 1869, 1225));
 16 |         lib.add(Book("Animal Farm", "George Orwell", 1945, 112));
 17 |         lib.add(Book("The Hobbit", "J.R.R. Tolkien", 1937, 310));
 18 |         lib.add(Book("Foundation", "Isaac Asimov", 1951, 255));
 19 |
 20 |         std::cout << "Forward order:\n" << lib << "\n\nReverse order:\n";
 21 |         lib.printReverse(std::cout);
 22 |         std::cout << "\n\nFirst book: " << lib.first().description() << '\n';
 23 |         try {
 24 |             const Library empty;
 25 |             (void)empty.first();
 26 |         } catch (const std::out_of_range& error) {
 27 |             std::cout << "Empty library: " << error.what() << '\n';
 28 |         }
 29 |
 30 |         std::vector<Book> example = {Book("Dune", "Frank Herbert", 1965, 412),
 31 |                                      Book("1984", "George Orwell", 1949, 328)};
 32 |         std::sort(example.begin(), example.end(), compareByYear);
 33 |         std::cout << "\nFree function (oldest first):\n";
 34 |         for (const Book& book : example) std::cout << book.description() << '\n';
 35 |         for (bool ascending : {true, false}) {
 36 |             std::sort(example.begin(), example.end(), CompareByYear(ascending));
 37 |             std::cout << "Stateful functor, ascending=" << std::boolalpha << ascending << ":\n";
 38 |             for (const Book& book : example) std::cout << book.description() << '\n';
 39 |         }
 40 |
 41 |         lib.sortByYear();
 42 |         std::cout << "\nBy year (default ascending):\n" << lib << '\n';
 43 |         lib.sortByPages();
 44 |         std::cout << "\nBy pages (functor):\n" << lib << '\n';
 45 |         lib.sortByTitle();
 46 |         std::cout << "\nBy title (lambda):\n" << lib << '\n';
 47 |         lib.sortByYear(true);
 48 |         std::cout << "\nBy year ascending (capturing lambda):\n" << lib << '\n';
 49 |         lib.sortByYear(false);
 50 |         std::cout << "\nBy year descending (capturing lambda):\n" << lib << '\n';
 51 |
 52 |         std::cout << "\nIndex of 1984: " << lib.findByTitle("1984")
 53 |                   << "\nIndex of Missing: " << lib.findByTitle("Missing")
 54 |                   << "\n\nGeorge Orwell:\n" << lib.findByAuthor("George Orwell")
 55 |                   << "\n\nYears 1900-1950 inclusive:\n" << lib.findByYearRange(1900, 1950) << '\n';
 56 |         Book checked_out("Brave New World", "Aldous Huxley", 1932, 311);
 57 |         checked_out.checkout();
 58 |         lib.add(checked_out);
 59 |         std::cout << "\nBefore removal:\n" << lib
 60 |                   << "\nTotal: " << lib.size() << ", available: " << lib.countAvailable() << '\n';
 61 |         lib.removeByAuthor("George Orwell");
 62 |         std::cout << "\nAfter removing George Orwell:\n" << lib << "\nSize: " << lib.size() << '\n';
 63 |         lib.removeUnavailable();
 64 |         std::cout << "\nAfter removing unavailable books:\n" << lib << "\nSize: " << lib.size() << '\n';
 65 |         lib.removeByAuthor("Missing author");
 66 |         std::cout << "\nAfter removing a missing author:\n" << lib << "\nSize: " << lib.size() << '\n';
 67 |     } catch (const std::exception& error) {
 68 |         std::cerr << "Error: " << error.what() << '\n';
 69 |         return 1;
 70 |     }
 71 |     return 0;
 72 | }
```

</details>
<a id="section-4"></a>

## 4. Что такое функтор и как лямбда связана с классом

Функтор — объект типа с operator(). Для CompareByPages:

```cpp
CompareByPages less_pages;
bool result = less_pages(first, second);
// по смыслу: less_pages.operator()(first, second)
```

В отличие от обычной функции, объект легко хранит параметры. CompareByYear хранит bool ascending_. Один и тот же тип компаратора может сравнивать по возрастанию или убыванию в зависимости от состояния экземпляра.

Лямбда `[ascending](const Book& a, const Book& b) { ... }` создаёт объект уникального безымянного типа замыкания. Упрощённая модель:

```cpp
struct YearComparatorModel {
    bool ascending;
    bool operator()(const Book& a, const Book& b) const {
        return ascending ? a.year() < b.year() : a.year() > b.year();
    }
};
```

Это модель для понимания, а не обещание, что компилятор создаст класс с таким именем и точным расположением полей. По умолчанию operator() обычной лямбды const; mutable понадобился бы для изменения захваченной копии.

В `[&title]` хранится доступ к исходной строке по ссылке: строка не копируется, но обязана существовать во время вызова. Здесь find_if выполняется синхронно и лямбда не сохраняется в Library, поэтому ссылка на параметр корректна. Возвращать такую лямбду для позднего вызова после уничтожения title было бы опасно.

В `[from,to]` и `[ascending]` копируются маленькие значения, что естественно для независимого предиката. `[ ]` означает отсутствие захвата. Наличие захвата само по себе не означает выделение памяти в куче.

<a id="section-5"></a>

## 5. Как работает сортировка и что она требует

`std::sort(begin,end,comp)` переставляет сами Book, а не создаёт новую библиотеку. Компаратор не сообщает, насколько одна книга больше другой: он возвращает bool «a должна стоять перед b».

Требуется **строгий слабый порядок**. В практическом чтении:

```text
comp(a,a) == false
comp(a,b) == true → comp(b,a) == false
comp(a,b) AND comp(b,c) → comp(a,c)
эквивалентность (!comp(a,b) AND !comp(b,a)) тоже согласована транзитивно
```

Для целочисленного года `<` и `>` удовлетворяют этим требованиям. `<=` и `>=` не годятся: для равных элементов comp(a,a) станет true. Предикат не должен менять книги, случайно переключать направление во время сортировки или зависеть от изменяющегося внешнего счётчика сравнений.

При одинаковом годе нет дополнительного сравнения по названию. std::sort не обещает сохранения взаимного порядка таких книг. Если это нужно, используют stable_sort либо явно вводят второй ключ. В тесте равных ключей проверяется сохранность обеих книг без требования конкретного взаимного расположения.

В C++17 std::sort имеет оценку O(n log n) сравнений. Распространённая реализация — introsort с переключением стратегий, но стандарт не требует ровно эту схему. Для сравнения строк стоимость одного сравнения может зависеть от длины общего префикса, поэтому O(n log n) не означает одинаковое число машинных операций для коротких и длинных названий. [Справка: std::sort](https://en.cppreference.com/w/cpp/algorithm/sort.html).

<a id="section-6"></a>

## 6. Трассировка результатов на шести книгах

| Сортировка | Порядок названий |
|---|---|
| Исходный | Dune → 1984 → War and Peace → Animal Farm → The Hobbit → Foundation |
| Год ↑ | War and Peace → The Hobbit → Animal Farm → 1984 → Foundation → Dune |
| Год ↓ | Dune → Foundation → 1984 → Animal Farm → The Hobbit → War and Peace |
| Страницы ↑ | Animal Farm (112) → Foundation (255) → The Hobbit (310) → 1984 (328) → Dune (412) → War and Peace (1225) |
| Название | 1984 → Animal Farm → Dune → Foundation → The Hobbit → War and Peace |

После последней сортировки main по убыванию года индекс 1984 равен 2, а не 1 как в исходном порядке. Индекс отражает **текущую позицию**, он не постоянный ID книги.

Фильтр Orwell в этом состоянии возвращает 1984 и Animal Farm; диапазон 1900–1950 — 1984, Animal Farm, The Hobbit. Они идут в порядке исходной для фильтра библиотеки, а не автоматически по возрастанию года.

<a id="section-7"></a>

## 7. Поиски: что делает каждый алгоритм

### findByTitle

find_if проходит слева направо, пока предикат не вернёт true. Если не найдено ни одной книги, результат равен end. Только после проверки этого случая вычисляется индекс.

Для vector distance(begin,it) работает как разность позиций за O(1). Для некоторых других категорий итераторов std::distance пришлось бы идти по диапазону за O(n). Поэтому обобщённый синтаксис не означает одинаковую стоимость для любого контейнера.

Результат int выбран заданием. На библиотеке больше INT_MAX элементов приведение расстояния к int не выражает все индексы корректно; для промышленного API лучше другой тип или optional<size_t>. Эта реализация не меняет требуемую сигнатуру ради гипотетического масштаба.

### findByAuthor — почему цикл не квадратичный

Первый поиск начинает с begin, следующий — с позиции после найденного элемента. Уже просмотренный префикс не просматривается заново. За все вызовы find_if каждая исходная книга проверяется не более одного раза: O(n) проверок, плюс копирование k совпадений.

Если забыть ++it, поиск снова найдёт ту же книгу и цикл не завершится. Если каждый раз начинать с begin, можно повторять уже найденный префикс и получить неверный алгоритм.

### findByYearRange и back_inserter

copy_if проверяет все n книг и копирует подходящие в результат. back_inserter адаптирует запись через выходной итератор к push_back. Пустой result не содержит заранее созданных Book, но по мере совпадений добавляются настоящие копии.

Писать результат в result.books_.begin() пустого vector без предварительного создания элементов нельзя: там нет доступных объектов для присваивания. reserve не заменяет resize или push_back.

При from>to условие невозможно выполнить, и текущий контракт естественно возвращает пустую библиотеку. Исключения для перевёрнутого диапазона не реализованы.

### countAvailable

count_if вызывает `isAvailable()` для каждой книги. Его результат — количество, не число страниц и не список совпадений. Возвращённое значение size_t не бывает отрицательным.

<a id="section-8"></a>

## 8. Erase-remove под капотом

Пусть книги имеют условные метки:

```text
[A оставить, B удалить, C удалить, D оставить, E оставить]
```

remove_if уплотняет сохраняемые элементы в начало:

```text
[A, D, E | хвост с неуточнёнными значениями]
          ↑ возвращённый новый логический конец
```

Алгоритм не меняет size контейнера. Он перемещает/присваивает элементы в уже существующие позиции и сохраняет порядок оставшихся. Про хвост нельзя предполагать, что там точно лежат B и C: значения могут быть перемещёнными или повторяющимися, и полагаться на их содержимое нельзя.

`erase(new_end, books_.end())` уничтожает хвост и уменьшает size до 3. Поэтому нужен **оба** шага. Если удалить только одну найденную позицию, соседние совпадения легко пропустить при неверном индексном цикле; erase-remove решает массовый случай одним проходом.

Capacity при erase обычно остаётся прежней, и API не обещает освобождения буфера. Недействительными становятся итераторы и ссылки на удалённые позиции и следующие за ними. Во время remove_if до erase физические позиции ещё существуют, но логически в них уже могут находиться другие книги: «адрес жив» не значит «по адресу та же книга».

<a id="section-9"></a>

## 9. Копии, возвраты и доступность

Library владеет vector значений. `findByAuthor()` и `findByYearRange()` возвращают новые независимые контейнеры. Изменение результата не меняет исходный набор и статусы его книг.

В `return result;` компилятор может применить NRVO и построить результат сразу в месте назначения. Для именованной локальной переменной NRVO разрешено, но не является общей гарантией C++17. Если оно не применяется, подходящий перемещающий путь для Library/vector позволяет передать владение буфером; не нужно заранее писать `return std::move(result)`, это способно помешать NRVO.

В `first()` копируется Book из элемента vector: это другой случай, не возврат локальной переменной result. Копия может менять доступность независимо. Возврат значения также избавляет клиента от ссылки во внутренний vector, которая могла бы стать висячей после добавления с перераспределением.

Ни sort, ни фильтрация не должны сбрасывать is_available_: это обычное поле Book, перемещаемое или копируемое вместе с остальными данными. Тесты специально проверяют это свойство.

<a id="section-10"></a>

## 10. Стоимость операций

Пусть n — книг в источнике, k — найденных книг, L — характерная длина сравниваемой строки.

| Операция | Время | Дополнительные объекты/память |
|---|---|---|
| first | O(1) по числу книг + копия текста одной Book | Одна копия Book |
| Прямой/обратный вывод | O(n) обходов + длина выводимого текста | Буферы строк описания/потока |
| sortByYear / sortByPages | O(n log n) сравнений | Зависит от реализации алгоритма |
| sortByTitle | O(n log n) сравнений, каждое до O(L) | Зависит от реализации |
| findByTitle | До n сравнений, каждое до O(L) | Нет новой библиотеки |
| findByAuthor | O(n) проверок строк + копии k книг | O(k) Book и их строки |
| findByYearRange | O(n) проверок + копии k книг | O(k) Book и их строки |
| countAvailable | O(n) | O(1) счётчик |
| removeByAuthor / removeUnavailable | O(n) проверок и сдвигов | Без отдельного результирующего vector |

Оценка O(1) здесь означает независимость от числа книг, а не нулевую стоимость копирования произвольно длинного названия. Про дополнительную память sort не следует обещать точное число байт или обязательный алгоритм без привязки к реализации.

<a id="section-11"></a>

## 11. Принципы и паттерны

- **Iterator:** позиции и диапазоны отделяют алгоритм от способа хранения. В STL это обобщённая реализация идеи итератора, часто без виртуального интерфейса.
- **Strategy как приём выбора политики:** sort получает отдельный компаратор. Это стратегия сравнения, передаваемая шаблонному алгоритму; отдельной классической иерархии Strategy с virtual здесь нет.
- **Функтор с состоянием:** CompareByYear хранит направление. Лямбда — компактный способ записать объект вызова рядом с использованием.
- **Erase-remove:** стандартная идиома C++17 для удаления по условию; это не отдельный GoF-паттерн.
- **DRY:** готовые алгоритмы заменяют вручную написанные сортировки и подсчёты.
- **Инкапсуляция:** books_ закрыт, клиент не может случайно обойти API библиотеки.
- **Композиция и RAII:** Library содержит vector значений, которые автоматически уничтожаются.
- **Const-correctness:** поиск/печать/подсчёт доступны у const Library и не меняют исходное состояние.

Не требуется называть эти фильтры полноценным CQRS, а контейнер — базой данных. Они возвращают копии в памяти, не выполняют SQL, не сохраняют данные на диск и не обеспечивают транзакции.

<a id="section-12"></a>

## 12. Устройство 52 проверок

В tests.cpp строки 13–25 — локальный failures, check и шаблон проверки исключений; 27–40 — преобразование Library в текст и проверка порядка через индексы; 42–51 — фикстура из шести книг.

- 53–84: Book, инварианты, статусы, три компаратора и их применение со sort.
- 86–129: точный прямой и обратный вывод, независимая первая копия, возвращаемый поток, все сортировки, равные ключи.
- 131–186: поиск первой/средней/последней позиции, отсутствие совпадений, дубликаты, авторы, включённые границы, независимость результатов, статусы, массовое удаление и соседние совпадения.
- 188–208: пустой и одноэлементный контейнеры, исключение first, безопасные пустые сортировки и удаления.
- 211–223: запуск групп, обработка неожиданного исключения, финальный код завершения.

Тесты сравнивают поведение, а не конкретный внутренний алгоритм sort. Они не требуют стабильного порядка равных ключей, потому что API этого не обещает.

<a id="section-13"></a>

## 13. Вопросы для защиты

**Почему end нельзя разыменовать?** Он обозначает границу после последнего элемента, а не существующий Book.

**Чем компаратор отличается от предиката?** В данном контексте предикат проверяет одну книгу, компаратор задаёт порядок пары книг; оба возвращают bool.

**Где хранится ascending в лямбде?** В состоянии объекта замыкания, захваченном по значению.

**Почему findByAuthor с несколькими find_if остаётся линейным?** Каждый новый поиск начинается после предыдущего совпадения; просмотренные элементы не повторяются.

**Зачем back_inserter, если есть begin?** Выходной диапазон ещё не содержит живых Book. Адаптер создаёт новые элементы через push_back вместо записи в несуществующие позиции.

**Почему remove_if не уменьшил size?** Алгоритм работает с диапазоном, не управляет размером контейнера; окончательно удаляет хвост vector::erase.

**Почему по равному году нельзя возвращать true?** Нарушается строгий порядок и требования сортировки.

**Будут ли Orwell-книги отсортированы по названию после findByAuthor?** Только если источник уже был в таком порядке; фильтр сохраняет порядок источника.

**Почему first не возвращает const Book&?** Задание требует копию; она не зависит от дальнейших перераспределений внутреннего vector.

**Обязательно ли лямбда медленнее класса-функтора?** Нет, оба могут быть специализированы и встроены компилятором; измерять нужно конкретную сборку.

<a id="section-14"></a>

## 14. Сборка

```bash
g++ -std=c++17 -Wall -Wextra -pedantic book.cpp library.cpp main.cpp -o practice_demo
./practice_demo
g++ -std=c++17 -Wall -Wextra -pedantic book.cpp library.cpp tests.cpp -o practice_tests
./practice_tests
```

В этой ветке book.cpp пишется со строчной буквы. GitHub Actions собирает и запускает оба исполняемых файла; завершение тестов с ненулевым кодом отмечает проверку неуспешной.

Справка по объектам замыканий и захватам: [cppreference: lambda expressions](https://en.cppreference.com/w/cpp/language/lambda.html). Основной материал выше объясняет существующие методы этой ветки, а не добавляет новые API.

<a id="section-15"></a>

## Приложение: разбор тестового файла и автоматической проверки

### `tests.cpp`

[Открыть исходник](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/8732e2b958bb76a9827750d98685b2a03a9f7681/tests.cpp).

| Строки | Что происходит и зачем |
|---|---|
| [1–11](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/8732e2b958bb76a9827750d98685b2a03a9f7681/tests.cpp#L1) | Заголовки тестируемых классов, алгоритмов, фикстур и потоков. |
| [13–25](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/8732e2b958bb76a9827750d98685b2a03a9f7681/tests.cpp#L13) | Локальные failures/check; шаблон throws принимает тип ожидаемого исключения и вызываемое действие. |
| [27–40](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/8732e2b958bb76a9827750d98685b2a03a9f7681/tests.cpp#L27) | text преобразует библиотеку в текст, order сопоставляет размер и текущие индексы ожидаемых названий. |
| [42–51](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/8732e2b958bb76a9827750d98685b2a03a9f7681/tests.cpp#L42) | sample создаёт одинаковый набор из шести книг для независимых проверок. |
| [53–84](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/8732e2b958bb76a9827750d98685b2a03a9f7681/tests.cpp#L53) | Инварианты Book, статусы и строгие сравнения всех компараторов. |
| [86–129](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/8732e2b958bb76a9827750d98685b2a03a9f7681/tests.cpp#L86) | Итераторный вывод, независимая первая копия, потоковая цепочка, сортировки и равные ключи. |
| [131–186](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/8732e2b958bb76a9827750d98685b2a03a9f7681/tests.cpp#L131) | Поиски, фильтры, копии, статусы, удаление и крайние случаи соседних совпадений. |
| [188–208](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/8732e2b958bb76a9827750d98685b2a03a9f7681/tests.cpp#L188) | Пустой и одноэлементный контейнеры, безопасная обработка первого элемента. |
| [211–223](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/8732e2b958bb76a9827750d98685b2a03a9f7681/tests.cpp#L211) | Запуск групп, неожиданное исключение превращается в FAIL, итог даёт код процесса. |

<details>
<summary>Полный исходник с номерами строк</summary>

```text
  1 | #include "library.h"
  2 | #include "book_comparators.h"
  3 |
  4 | #include <algorithm>
  5 | #include <exception>
  6 | #include <initializer_list>
  7 | #include <iostream>
  8 | #include <sstream>
  9 | #include <stdexcept>
 10 | #include <string>
 11 | #include <vector>
 12 |
 13 | namespace {
 14 | int failures = 0;
 15 |
 16 | void check(bool condition, const std::string& name) {
 17 |     std::cout << (condition ? "[PASS] " : "[FAIL] ") << name << '\n';
 18 |     if (!condition) ++failures;
 19 | }
 20 |
 21 | template <typename Exception, typename Action>
 22 | bool throws(Action action) {
 23 |     try { action(); } catch (const Exception&) { return true; }
 24 |     return false;
 25 | }
 26 |
 27 | std::string text(const Library& library) {
 28 |     std::ostringstream os;
 29 |     os << library;
 30 |     return os.str();
 31 | }
 32 |
 33 | bool order(const Library& library, std::initializer_list<std::string> titles) {
 34 |     if (library.size() != titles.size()) return false;
 35 |     int index = 0;
 36 |     for (const auto& title : titles) {
 37 |         if (library.findByTitle(title) != index++) return false;
 38 |     }
 39 |     return true;
 40 | }
 41 |
 42 | Library sample() {
 43 |     Library lib;
 44 |     lib.add(Book("Dune", "Frank Herbert", 1965, 412));
 45 |     lib.add(Book("1984", "George Orwell", 1949, 328));
 46 |     lib.add(Book("War and Peace", "Leo Tolstoy", 1869, 1225));
 47 |     lib.add(Book("Animal Farm", "George Orwell", 1945, 112));
 48 |     lib.add(Book("The Hobbit", "J.R.R. Tolkien", 1937, 310));
 49 |     lib.add(Book("Foundation", "Isaac Asimov", 1951, 255));
 50 |     return lib;
 51 | }
 52 |
 53 | void testBookAndComparators() {
 54 |     Book old("Old", "Author", 1450, 10);
 55 |     const Book recent("Recent", "Author", 2025, 20);
 56 |     check(old.title() == "Old" && old.author() == "Author" && old.year() == 1450 &&
 57 |           old.pages() == 10, "inherited constructor and getters");
 58 |     check(recent.description() == "Recent by Author (2025, 20 pages)", "inherited description format");
 59 |     check(throws<std::invalid_argument>([] { Book("", "A", 2000, 1); }) &&
 60 |           throws<std::invalid_argument>([] { Book("T", "", 2000, 1); }), "empty fields rejected");
 61 |     check(throws<std::invalid_argument>([] { Book("T", "A", 1449, 1); }) &&
 62 |           throws<std::invalid_argument>([] { Book("T", "A", 2026, 1); }), "inherited year limits preserved");
 63 |     check(throws<std::invalid_argument>([] { Book("T", "A", 2000, 0); }) &&
 64 |           throws<std::invalid_argument>([] { Book("T", "A", 2000, -1); }), "nonpositive pages rejected");
 65 |     check(recent.isAvailable(), "new book is available through const getter");
 66 |     old.checkout(); old.checkout();
 67 |     check(!old.isAvailable(), "repeated checkout is idempotent");
 68 |     old.returnBook(); old.returnBook();
 69 |     check(old.isAvailable(), "repeated return is idempotent");
 70 |     check(compareByYear(old, recent) && !compareByYear(recent, old) && !compareByYear(old, old),
 71 |           "free year comparator is strict");
 72 |     const CompareByPages pages;
 73 |     const CompareByYear ascending(true), descending(false);
 74 |     check(pages(old, recent) && !pages(recent, old) && !pages(old, old), "page functor is strict");
 75 |     check(ascending(old, recent) && !ascending(recent, old) && !ascending(old, old),
 76 |           "ascending stateful functor is strict");
 77 |     check(descending(recent, old) && !descending(old, recent) && !descending(old, old),
 78 |           "descending stateful functor is strict");
 79 |     std::vector<Book> books = {recent, old};
 80 |     std::sort(books.begin(), books.end(), compareByYear);
 81 |     check(books.front().title() == "Old", "std::sort accepts the free function");
 82 |     std::sort(books.begin(), books.end(), descending);
 83 |     check(books.front().title() == "Recent", "std::sort accepts the stateful functor");
 84 | }
 85 |
 86 | void testIteratorsAndSorts() {
 87 |     Library lib = sample();
 88 |     const Library& view = lib;
 89 |     const std::string initial = text(view);
 90 |     std::ostringstream reverse;
 91 |     view.printReverse(reverse);
 92 |     check(initial == "Dune by Frank Herbert (1965, 412 pages)\n"
 93 |                      "1984 by George Orwell (1949, 328 pages)\n"
 94 |                      "War and Peace by Leo Tolstoy (1869, 1225 pages)\n"
 95 |                      "Animal Farm by George Orwell (1945, 112 pages)\n"
 96 |                      "The Hobbit by J.R.R. Tolkien (1937, 310 pages)\n"
 97 |                      "Foundation by Isaac Asimov (1951, 255 pages)", "exact forward iterator output");
 98 |     check(reverse.str() == "Foundation by Isaac Asimov (1951, 255 pages)\n"
 99 |                            "The Hobbit by J.R.R. Tolkien (1937, 310 pages)\n"
100 |                            "Animal Farm by George Orwell (1945, 112 pages)\n"
101 |                            "War and Peace by Leo Tolstoy (1869, 1225 pages)\n"
102 |                            "1984 by George Orwell (1949, 328 pages)\n"
103 |                            "Dune by Frank Herbert (1965, 412 pages)", "exact reverse iterator output");
104 |     check(text(lib) == initial, "reverse output does not reorder storage");
105 |     Book copy = view.first(); copy.checkout();
106 |     check(copy.title() == "Dune" && view.first().isAvailable(), "first returns an independent copy");
107 |     std::ostringstream chain;
108 |     check(&(chain << view) == &chain, "output operator returns its stream");
109 |     lib.sortByYear();
110 |     check(order(lib, {"War and Peace", "The Hobbit", "Animal Farm", "1984", "Foundation", "Dune"}),
111 |           "default sort orders all years ascending");
112 |     lib.sortByYear(false);
113 |     check(order(lib, {"Dune", "Foundation", "1984", "Animal Farm", "The Hobbit", "War and Peace"}),
114 |           "descending lambda orders all years");
115 |     lib.sortByYear(true);
116 |     check(lib.first().title() == "War and Peace", "explicit ascending restores the oldest first");
117 |     lib.sortByPages();
118 |     check(order(lib, {"Animal Farm", "Foundation", "The Hobbit", "1984", "Dune", "War and Peace"}),
119 |           "page functor sorts all books ascending");
120 |     lib.sortByTitle();
121 |     check(order(lib, {"1984", "Animal Farm", "Dune", "Foundation", "The Hobbit", "War and Peace"}),
122 |           "title lambda sorts lexicographically");
123 |     Library ties;
124 |     ties.add(Book("Same", "A", 2000, 100));
125 |     ties.add(Book("Same", "B", 2000, 100));
126 |     ties.sortByYear(); ties.sortByYear(false); ties.sortByPages(); ties.sortByTitle();
127 |     check(ties.size() == 2 && ties.findByAuthor("A").size() == 1 && ties.findByAuthor("B").size() == 1,
128 |           "equal sorting keys preserve both books without assuming stable order");
129 | }
130 |
131 | void testSearchAndRemoval() {
132 |     Library lib = sample();
133 |     const Library& view = lib;
134 |     const std::string initial = text(lib);
135 |     check(view.findByTitle("Dune") == 0 && view.findByTitle("1984") == 1 &&
136 |           view.findByTitle("Foundation") == 5, "title search returns first, middle and last indexes");
137 |     check(view.findByTitle("Missing") == -1 && view.findByTitle("dune") == -1,
138 |           "missing and differently cased titles return minus one");
139 |     Library duplicates = lib;
140 |     duplicates.add(Book("1984", "Other", 2000, 20));
141 |     check(duplicates.findByTitle("1984") == 1, "duplicate title search returns the first match");
142 |     Library authors = view.findByAuthor("George Orwell");
143 |     check(order(authors, {"1984", "Animal Farm"}), "author search finds nonadjacent matches in source order");
144 |     check(view.findByAuthor("Missing").size() == 0, "missing author gives empty library");
145 |     check(order(view.findByYearRange(1900, 1950), {"1984", "Animal Farm", "The Hobbit"}),
146 |           "year filter preserves source order");
147 |     check(order(view.findByYearRange(1945, 1949), {"1984", "Animal Farm"}), "year filter includes both endpoints");
148 |     check(order(view.findByYearRange(1965, 1965), {"Dune"}), "single year range is inclusive");
149 |     check(view.findByYearRange(2000, 1900).size() == 0 && view.findByYearRange(2000, 2010).size() == 0,
150 |           "reversed and unmatched ranges return empty libraries");
151 |     check(view.findByYearRange(1450, 2025).size() == 6 && view.countAvailable() == 6,
152 |           "full range and availability include all original books");
153 |     authors.remove(0);
154 |     check(text(lib) == initial, "filters and modifying their results do not change the source");
155 |
156 |     Book unavailable("Loan", "Lender", 2000, 50); unavailable.checkout();
157 |     lib.add(unavailable);
158 |     unavailable.returnBook();
159 |     check(lib.size() == 7 && lib.countAvailable() == 6, "add copies availability independently");
160 |     check(!view.findByAuthor("Lender").first().isAvailable() &&
161 |           !view.findByYearRange(2000, 2000).first().isAvailable(), "both filters preserve checkout status");
162 |     lib.sortByYear(); lib.sortByPages(); lib.sortByTitle();
163 |     check(lib.countAvailable() == 6, "sorts preserve availability");
164 |     lib.removeByAuthor("George Orwell");
165 |     check(order(lib, {"Dune", "Foundation", "Loan", "The Hobbit", "War and Peace"}) &&
166 |           lib.countAvailable() == 4, "erase-remove deletes every author match and preserves survivors");
167 |     lib.removeUnavailable();
168 |     check(order(lib, {"Dune", "Foundation", "The Hobbit", "War and Peace"}) &&
169 |           lib.countAvailable() == 4, "erase-remove deletes unavailable books and preserves survivor order");
170 |     const std::string remaining = text(lib);
171 |     lib.removeByAuthor("Missing"); lib.removeUnavailable();
172 |     lib.remove(-1); lib.remove(100);
173 |     check(text(lib) == remaining, "missing author, no unavailable books and invalid indexes do nothing");
174 |     lib.remove(1);
175 |     check(order(lib, {"Dune", "The Hobbit", "War and Peace"}), "inherited index removal still works");
176 |
177 |     Library adjacent;
178 |     adjacent.add(Book("A", "Same", 2000, 1)); adjacent.add(Book("B", "Same", 2000, 1));
179 |     adjacent.removeByAuthor("Same");
180 |     check(adjacent.size() == 0, "author removal handles adjacent matches and removes all books");
181 |     Library loans;
182 |     unavailable.checkout(); loans.add(unavailable); loans.add(unavailable);
183 |     check(loans.countAvailable() == 0, "all checked-out books count as zero available");
184 |     loans.removeUnavailable();
185 |     check(loans.size() == 0, "unavailable removal handles adjacent matches and removes all books");
186 | }
187 |
188 | void testEmptyAndSingleton() {
189 |     Library empty;
190 |     const Library& view = empty;
191 |     std::ostringstream reverse;
192 |     view.printReverse(reverse);
193 |     check(view.size() == 0 && text(view).empty() && reverse.str().empty(), "empty outputs contain no stray newline");
194 |     check(throws<std::out_of_range>([&] { view.first(); }), "first rejects an empty library");
195 |     check(view.findByTitle("A") == -1 && view.findByAuthor("A").size() == 0 &&
196 |           view.findByYearRange(1450, 2025).size() == 0 && view.countAvailable() == 0,
197 |           "empty searches and availability are safe");
198 |     empty.sortByYear(); empty.sortByYear(false); empty.sortByPages(); empty.sortByTitle();
199 |     empty.removeByAuthor("A"); empty.removeUnavailable(); empty.remove(0);
200 |     check(empty.size() == 0, "all empty sorts and removals are safe");
201 |     empty.add(Book("Only", "A", 2000, 1));
202 |     empty.sortByYear(); empty.sortByYear(false); empty.sortByPages(); empty.sortByTitle();
203 |     std::ostringstream single_reverse;
204 |     empty.printReverse(single_reverse);
205 |     check(order(empty, {"Only"}) && text(empty) == single_reverse.str(), "singleton sorts and reverse output work");
206 |     empty.remove(0);
207 |     check(empty.size() == 0, "inherited remove can delete the last book");
208 | }
209 | }
210 |
211 | int main() {
212 |     try {
213 |         testBookAndComparators();
214 |         testIteratorsAndSorts();
215 |         testSearchAndRemoval();
216 |         testEmptyAndSingleton();
217 |     } catch (const std::exception& error) {
218 |         check(false, std::string("unexpected exception: ") + error.what());
219 |     }
220 |     if (failures == 0) std::cout << "All tests passed.\n";
221 |     else std::cout << failures << " test(s) failed.\n";
222 |     return failures == 0 ? 0 : 1;
223 | }
```

</details>

### `.github/workflows/practice-nine.yml`

[Открыть исходник](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/8732e2b958bb76a9827750d98685b2a03a9f7681/.github/workflows/practice-nine.yml).

| Строки | Что происходит и зачем |
|---|---|
| [1–8](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/8732e2b958bb76a9827750d98685b2a03a9f7681/.github/workflows/practice-nine.yml#L1) | Имя workflow и события: push/PR ограничены этой веткой, workflow_dispatch позволяет ручной запуск. |
| [10–14](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/8732e2b958bb76a9827750d98685b2a03a9f7681/.github/workflows/practice-nine.yml#L10) | Job работает на ubuntu-latest; checkout скачивает состояние проверяемого коммита. |
| [15–18](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/8732e2b958bb76a9827750d98685b2a03a9f7681/.github/workflows/practice-nine.yml#L15) | Сначала собирается демонстрационная программа и показывается её вывод. |
| [19–20](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/8732e2b958bb76a9827750d98685b2a03a9f7681/.github/workflows/practice-nine.yml#L19) | Тесты собираются отдельно, чтобы в исполняемом файле был только один main. |
| [21–26](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/8732e2b958bb76a9827750d98685b2a03a9f7681/.github/workflows/practice-nine.yml#L21) | Bash pipefail сохраняет ошибку тестов в конвейере с tee; вывод пишется в файл и проверяется итоговая строка успеха. |

<details>
<summary>Полный исходник с номерами строк</summary>

```text
  1 | name: Practice nine
  2 |
  3 | on:
  4 |   push:
  5 |     branches: [Practice_nine]
  6 |   pull_request:
  7 |     branches: [Practice_nine]
  8 |   workflow_dispatch:
  9 |
 10 | jobs:
 11 |   build-test-and-demo:
 12 |     runs-on: ubuntu-latest
 13 |     steps:
 14 |       - uses: actions/checkout@v4
 15 |       - name: Build demonstration
 16 |         run: g++ -std=c++17 -Wall -Wextra -pedantic book.cpp library.cpp main.cpp -o practice_demo
 17 |       - name: Show demonstration output
 18 |         run: ./practice_demo
 19 |       - name: Build tests
 20 |         run: g++ -std=c++17 -Wall -Wextra -pedantic book.cpp library.cpp tests.cpp -o practice_tests
 21 |       - name: Run tests and show results
 22 |         shell: bash
 23 |         run: |
 24 |           set -o pipefail
 25 |           ./practice_tests | tee test-output.txt
 26 |           grep -Fq "All tests passed." test-output.txt
```

</details>
