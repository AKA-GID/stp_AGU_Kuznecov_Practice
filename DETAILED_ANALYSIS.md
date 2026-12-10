# Практическая №5: подробный разбор — наследование, виртуальные методы и контракт Book

Это учебный разбор **существующей реализации** из ветки [`Practice_five`](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/tree/Practice_five). Исходный код не изменён. Указанные номера строк относятся к коммиту [`61b74cf`](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/tree/61b74cf8e99e47ca3ac9b3718d4a514eac7d2434); при будущих изменениях ориентируйтесь также на имена функций.

Как читать: сначала общая идея и формулы, затем таблицы разбора по строкам и раскрываемые листинги, после них — поведение во время исполнения, принципы проектирования, ограничения и вопросы для защиты. Примеры улучшений помечены отдельно и не выдаются за уже реализованный код. Общие сведения о синтаксисе, памяти и сборке: [справочник C++](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/main/CPP_REFERENCE.md).

## Содержание

- [1. Зачем нужна эта работа](#section-1)
- [2. Контракт и принцип подстановки Лисков](#section-2)
- [3. Разбор исходников по строкам](#section-3)
- [4. Что происходит под капотом](#section-4)
- [5. Принципы и паттерны без натяжек](#section-5)
- [6. Тесты и их ограничения](#section-6)
- [7. Вопросы для защиты](#section-7)
- [8. Сборка](#section-8)
- [Приложение: разбор тестового файла и автоматической проверки](#section-9)

<a id="section-1"></a>

## 1. Зачем нужна эта работа

Есть обычная книга `Book` и электронная `Ebook`. Электронная версия должна подходить клиенту, который умеет работать с книгой: хранить непустое название, разрешать допустимые изменения и предоставлять описание. При этом она добавляет URL и сообщение о скачивании.

Иерархия:

```text
Book: название, автор, год, страницы, доступность
  ↑ public-наследование
Ebook: базовая часть Book + собственное поле url_
```

`Ebook` содержит **базовый подобъект** `Book`. В нём находятся базовые поля. Наследник не создаёт второе независимое название и не получает права прямого доступа к `private`-полям. Он использует публичные методы базы.

### Какие понятия здесь различаются

| Понятие | Конкретный пример | Когда определяется поведение |
|---|---|---|
| Наследование | `class Ebook : public Book` | Компилятор строит отношение типов |
| Переопределение | `Ebook::description()` заменяет виртуальную реализацию | Проверяется компилятором, выбирается при вызове |
| Динамический полиморфизм | `const Book& ref = ebook; ref.description()` | Учитывается фактический тип объекта |
| Перегрузка | Несколько функций одного имени с разными параметрами | В этой работе не является основной темой |
| Делегирование поведения | `Book::updateTitle(...)` внутри метода наследника | Явно вызывается базовая реализация |
| Срезка объекта | `Book copy = ebook` | Копируется только базовая часть |

Слово «делегирование» здесь описывает передачу работы другому методу. Это не делегирующий конструктор: конструктор `Ebook` инициализирует базовую часть, а не вызывает другой конструктор `Ebook`.

<a id="section-2"></a>

## 2. Контракт и принцип подстановки Лисков

Контракт — обещания типа своему клиенту. Обозначим инвариант книги:

```text
I(book) = title непустое
       AND author непустое
       AND 1450 ≤ year ≤ 2025
       AND pages > 0
```

**Инвариант** должен выполняться после успешного конструирования и после завершения публичных изменений. Это не означает, что все поля можно менять напрямую и затем «починить» объект позднее.

Для `updateTitle(new_title)`:

- предусловие успешного обновления: `new_title` непустое, остальное состояние книги уже корректно;
- постусловие успеха: `title() == new_title`, остальные поля сохранены;
- поведение ошибки: `std::invalid_argument`, прежнее название сохраняется при отклонении входа проверкой.

Для подтипа нельзя требовать от существующего клиента больше, чем требовала база, и нельзя обещать меньше. Поэтому запрет коротких непустых названий только для `Ebook` ломает подстановку: база принимает `"1984"`, а наследник внезапно отказывает.

### Три нарушения из задания

1. **Инвариант:** сделать поля `protected` и присвоить `title_ = ""`. В текущей версии поля `private`, такой код наследника не компилируется. `protected` не является универсальным улучшением доступа: оно позволяет наследникам обходить проверки.
2. **Предусловие:** отклонять строки длиной меньше пяти. Текущий наследник делегирует базовой проверке и принимает любое непустое название.
3. **Постусловие:** возвращать в описании только URL. При принятом в задаче смысловом контракте клиент ожидает название, автора и год; текущий код сохраняет базовое описание и добавляет URL.

Точность формулировки важна: если контракт требовал бы **строго идентичную строку** без добавлений, даже дописанный URL изменил бы его. Здесь предполагается расширяемое описание, содержащее базовые сведения, что явно задано учебным условием.

<a id="section-3"></a>

## 3. Разбор исходников по строкам

### `Book.h`

[Открыть исходник](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/61b74cf8e99e47ca3ac9b3718d4a514eac7d2434/Book.h).

| Строки | Что происходит и зачем |
|---|---|
| [1–4](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/61b74cf8e99e47ca3ac9b3718d4a514eac7d2434/Book.h#L1) | Include guard защищает от повторного объявления класса в одной единице трансляции. `<string>` объявляет `std::string`. |
| [6–8](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/61b74cf8e99e47ca3ac9b3718d4a514eac7d2434/Book.h#L6) | Объявляется класс и публичный конструктор. Полностью заполненная книга создаётся сразу; конструктора без аргументов нет. |
| [11–15](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/61b74cf8e99e47ca3ac9b3718d4a514eac7d2434/Book.h#L11) | Геттеры доступны на const-объектах. Строки возвращаются по `const&`, маленькие числа и `bool` — по значению. |
| [16](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/61b74cf8e99e47ca3ac9b3718d4a514eac7d2434/Book.h#L16) | `virtual` разрешает выбирать описание по фактическому типу. Метод не чисто виртуальный: у Book есть собственная реализация. |
| [19–20](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/61b74cf8e99e47ca3ac9b3718d4a514eac7d2434/Book.h#L19) | Выдача и возврат меняют только доступность. Они невиртуальные: наследник наследует одинаковую операцию. |
| [23–26](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/61b74cf8e99e47ca3ac9b3718d4a514eac7d2434/Book.h#L23) | Виртуален только updateTitle; остальные сеттеры обычные. Это выбор текущего примера, а не требование делать все сеттеры виртуальными. |
| [28–35](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/61b74cf8e99e47ca3ac9b3718d4a514eac7d2434/Book.h#L28) | Проверка и данные private. Инициализатор `= true` задаёт начальный статус; явный инициализатор в конструкторе имеет приоритет. |
| [36](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/61b74cf8e99e47ca3ac9b3718d4a514eac7d2434/Book.h#L36) | Завершение класса. Здесь нет объявления виртуального деструктора — существенное ограничение при полиморфном удалении. |
| [38–51](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/61b74cf8e99e47ca3ac9b3718d4a514eac7d2434/Book.h#L38) | Свободные функции из предыдущей практической показывают копию, ссылку, const-ссылку и nullable-указатель. Они не являются методами Book. |
| [53](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/61b74cf8e99e47ca3ac9b3718d4a514eac7d2434/Book.h#L53) | Конец защиты заголовка. |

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
 10 |     // Геттеры
 11 |     const std::string& title() const;
 12 |     const std::string& author() const;
 13 |     int year() const;
 14 |     int pages() const;
 15 |     bool isAvailable() const;
 16 |     virtual std::string description() const;
 17 |
 18 |     // Управление доступностью
 19 |     void checkout();
 20 |     void returnBook();
 21 |
 22 |     // Сеттеры с валидацией
 23 |     virtual void updateTitle(std::string new_title);
 24 |     void updateAuthor(std::string new_author);
 25 |     void updateYear(int new_year);
 26 |     void updatePages(int new_pages);
 27 |
 28 | private:
 29 |     bool isValidData(std::string title, std::string author, int year, int pages) const;
 30 |
 31 |     std::string title_;
 32 |     std::string author_;
 33 |     int year_;
 34 |     int pages_;
 35 |     bool is_available_ = true;
 36 | };
 37 |
 38 | // Меняет названия только у локальных копий книг.
 39 | void swap_titles_by_value(Book b1, Book b2);
 40 |
 41 | // Меняет названия у исходных объектов книг.
 42 | void swap_titles_by_reference(Book& b1, Book& b2);
 43 |
 44 | // Возвращает true, если первая книга издана раньше второй.
 45 | bool is_older(const Book& b1, const Book& b2);
 46 |
 47 | // Меняет названия у книг, на которые указывают b1 и b2.
 48 | void swap_titles_by_pointer(Book* b1, Book* b2);
 49 |
 50 | // Возвращает true, если указатель не пустой и книга доступна.
 51 | bool is_book_available(const Book* book);
 52 |
 53 | #endif
```

</details>

### `Book.cpp`

[Открыть исходник](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/61b74cf8e99e47ca3ac9b3718d4a514eac7d2434/Book.cpp).

| Строки | Что происходит и зачем |
|---|---|
| [1–4](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/61b74cf8e99e47ca3ac9b3718d4a514eac7d2434/Book.cpp#L1) | Сначала подключён собственный интерфейс, затем заголовки исключений и строк. Это помогает выявлять неполноту заголовка. |
| [8–15](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/61b74cf8e99e47ca3ac9b3718d4a514eac7d2434/Book.cpp#L8) | Список инициализации создаёт поля; затем проверка либо разрешает завершение конструктора, либо бросает invalid_argument. При исключении успешно созданные поля уничтожаются автоматически. |
| [17–21](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/61b74cf8e99e47ca3ac9b3718d4a514eac7d2434/Book.cpp#L17) | Однострочные определения геттеров. `Book::` указывает принадлежность классу. Они не создают отдельную копию книги. |
| [23–25](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/61b74cf8e99e47ca3ac9b3718d4a514eac7d2434/Book.cpp#L23) | Описание строится конкатенацией строк. `std::to_string(year_)` переводит число в текст; количество страниц здесь в описание не входит. |
| [28–31](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/61b74cf8e99e47ca3ac9b3718d4a514eac7d2434/Book.cpp#L28) | Присваивание false/true идемпотентно: повторная выдача оставляет книгу выданной, повторный возврат — доступной. |
| [34–39](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/61b74cf8e99e47ca3ac9b3718d4a514eac7d2434/Book.cpp#L34) | Проверяется кандидат нового названия вместе с текущими полями. Только после успешной проверки выполняется присваивание. |
| [42–47](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/61b74cf8e99e47ca3ac9b3718d4a514eac7d2434/Book.cpp#L42) | Та же схема для автора: сначала проверка, затем запись. Сообщение ошибки относится к изменяемому полю. |
| [50–55](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/61b74cf8e99e47ca3ac9b3718d4a514eac7d2434/Book.cpp#L50) | Год допускается от 1450 до 2025 включительно. Верхняя граница зафиксирована в этой версии, а не вычисляется по часам. |
| [58–63](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/61b74cf8e99e47ca3ac9b3718d4a514eac7d2434/Book.cpp#L58) | Число страниц должно быть положительным. Страницы остаются int, поэтому дробное количество страниц не моделируется. |
| [66–77](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/61b74cf8e99e47ca3ac9b3718d4a514eac7d2434/Book.cpp#L66) | Централизован инвариант. `\|\|` означает достаточно одного неверного условия; ранние return завершают проверку. Строковые параметры сейчас копируются. |
| [79–83](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/61b74cf8e99e47ca3ac9b3718d4a514eac7d2434/Book.cpp#L79) | Параметры по значению — копии Book. Обмен названий меняет только их и исчезает после выхода; Ebook при передаче сюда по значению будет срезан. |
| [85–89](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/61b74cf8e99e47ca3ac9b3718d4a514eac7d2434/Book.cpp#L85) | Book& — псевдоним исходного объекта. Сеттеры меняют оригиналы; виртуальный updateTitle может вызвать реализацию подтипа. |
| [91–93](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/61b74cf8e99e47ca3ac9b3718d4a514eac7d2434/Book.cpp#L91) | Const-ссылки избегают копирования, чтение года не меняет книги. Более ранний год означает более старую книгу. |
| [95–103](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/61b74cf8e99e47ca3ac9b3718d4a514eac7d2434/Book.cpp#L95) | Указатели допускают nullptr: проверка выполняется до `->`. Затем обмен меняет объекты по адресам. Это не владение и память не освобождается. |
| [105–107](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/61b74cf8e99e47ca3ac9b3718d4a514eac7d2434/Book.cpp#L105) | Короткое замыкание `&&`: если book == nullptr, вызова `book->isAvailable()` не будет. |

<details>
<summary>Полный исходник с номерами строк</summary>

```text
  1 | #include "Book.h"
  2 |
  3 | #include <stdexcept>
  4 | #include <string>
  5 |
  6 |
  7 | // Конструктор с валидацией данных
  8 | Book::Book(std::string title, std::string author, int year, int pages)
  9 |     : title_(title), author_(author), year_(year), pages_(pages), is_available_(true) {
 10 |     if (!isValidData(title_, author_, year_, pages_)) {
 11 |         throw std::invalid_argument(
 12 |             "Некорректные данные книги: название и автор не должны быть пустыми, "
 13 |             "год - от 1450 до 2025, число страниц - больше 0");
 14 |     }
 15 | }
 16 |
 17 | const std::string& Book::title() const { return title_; }
 18 | const std::string& Book::author() const { return author_; }
 19 | int Book::year() const { return year_; }
 20 | int Book::pages() const { return pages_; }
 21 | bool Book::isAvailable() const { return is_available_; }
 22 |
 23 | std::string Book::description() const {
 24 |     return title_ + " by " + author_ + " (" + std::to_string(year_) + ")";
 25 | }
 26 |
 27 | // Управление доступностью книги
 28 | void Book::checkout() { is_available_ = false; }
 29 |
 30 | // Возвращает книгу в библиотеку
 31 | void Book::returnBook() { is_available_ = true; }
 32 |
 33 | // Обновляет название книги
 34 | void Book::updateTitle(std::string new_title) {
 35 |     if (!isValidData(new_title, author_, year_, pages_)) {
 36 |         throw std::invalid_argument("Название книги не может быть пустым");
 37 |     }
 38 |     title_ = new_title;
 39 | }
 40 |
 41 | // Обновляет автора книги
 42 | void Book::updateAuthor(std::string new_author) {
 43 |     if (!isValidData(title_, new_author, year_, pages_)) {
 44 |         throw std::invalid_argument("Автор книги не может быть пустым");
 45 |     }
 46 |     author_ = new_author;
 47 | }
 48 |
 49 | // Обновляет год издания книги
 50 | void Book::updateYear(int new_year) {
 51 |     if (!isValidData(title_, author_, new_year, pages_)) {
 52 |         throw std::invalid_argument("Год издания должен быть от 1450 до 2025");
 53 |     }
 54 |     year_ = new_year;
 55 | }
 56 |
 57 | // Обновляет количество страниц книги
 58 | void Book::updatePages(int new_pages) {
 59 |     if (!isValidData(title_, author_, year_, new_pages)) {
 60 |         throw std::invalid_argument("Число страниц должно быть больше 0");
 61 |     }
 62 |     pages_ = new_pages;
 63 | }
 64 |
 65 | // Проверяет корректность данных книги
 66 | bool Book::isValidData(std::string title, std::string author, int year, int pages) const {
 67 |     if (title.empty() || author.empty()) {
 68 |         return false;
 69 |     }
 70 |     if (year < 1450 || year > 2025) { // Год издания должен быть от 1450 до 2025
 71 |         return false;
 72 |     }
 73 |     if (pages <= 0) {
 74 |         return false;
 75 |     }
 76 |     return true;
 77 | }
 78 |
 79 | void swap_titles_by_value(Book b1, Book b2) {
 80 |     std::string temporary_title = b1.title();
 81 |     b1.updateTitle(b2.title());
 82 |     b2.updateTitle(temporary_title);
 83 | }
 84 |
 85 | void swap_titles_by_reference(Book& b1, Book& b2) {
 86 |     std::string temporary_title = b1.title();
 87 |     b1.updateTitle(b2.title());
 88 |     b2.updateTitle(temporary_title);
 89 | }
 90 |
 91 | bool is_older(const Book& b1, const Book& b2) {
 92 |     return b1.year() < b2.year();
 93 | }
 94 |
 95 | void swap_titles_by_pointer(Book* b1, Book* b2) {
 96 |     if (b1 == nullptr || b2 == nullptr) {
 97 |         return;
 98 |     }
 99 |
100 |     std::string temporary_title = b1->title();
101 |     b1->updateTitle(b2->title());
102 |     b2->updateTitle(temporary_title);
103 | }
104 |
105 | bool is_book_available(const Book* book) {
106 |     return book != nullptr && book->isAvailable();
107 | }
```

</details>

### `ebook.h`

[Открыть исходник](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/61b74cf8e99e47ca3ac9b3718d4a514eac7d2434/ebook.h).

| Строки | Что происходит и зачем |
|---|---|
| [1–6](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/61b74cf8e99e47ca3ac9b3718d4a514eac7d2434/ebook.h#L1) | Защита заголовка; полное определение Book нужно для наследования, одного предварительного объявления недостаточно. |
| [8–11](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/61b74cf8e99e47ca3ac9b3718d4a514eac7d2434/ebook.h#L8) | Публичное наследование допускает неявное преобразование Ebook& в Book&. Конструктор принимает данные базы и URL. |
| [13–14](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/61b74cf8e99e47ca3ac9b3718d4a514eac7d2434/ebook.h#L13) | url() возвращает строку по значению, download() объявлен const: он не меняет поля, но может печатать в поток. |
| [15–16](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/61b74cf8e99e47ca3ac9b3718d4a514eac7d2434/ebook.h#L15) | `override` требует совпадения с виртуальными методами базы, включая const. Ошибка сигнатуры обнаружится при компиляции. |
| [18–20](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/61b74cf8e99e47ca3ac9b3718d4a514eac7d2434/ebook.h#L18) | URL хранится только в наследнике. Private не запрещает базовой части существовать; запрещён прямой доступ к её закрытым полям. |
| [22](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/61b74cf8e99e47ca3ac9b3718d4a514eac7d2434/ebook.h#L22) | Конец include guard. |

<details>
<summary>Полный исходник с номерами строк</summary>

```text
  1 | #ifndef EBOOK_H
  2 | #define EBOOK_H
  3 |
  4 | #include <string>
  5 |
  6 | #include "Book.h"
  7 |
  8 | class Ebook : public Book {
  9 | public:
 10 |     Ebook(std::string title, std::string author, int year, int pages,
 11 |           std::string url);
 12 |
 13 |     std::string url() const;
 14 |     void download() const;
 15 |     std::string description() const override;
 16 |     void updateTitle(std::string new_title) override;
 17 |
 18 | private:
 19 |     std::string url_;
 20 | };
 21 |
 22 | #endif // EBOOK_H
```

</details>

### `ebook.cpp`

[Открыть исходник](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/61b74cf8e99e47ca3ac9b3718d4a514eac7d2434/ebook.cpp).

| Строки | Что происходит и зачем |
|---|---|
| [1–4](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/61b74cf8e99e47ca3ac9b3718d4a514eac7d2434/ebook.cpp#L1) | iostream нужен для cout, utility — для std::move. |
| [6–8](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/61b74cf8e99e47ca3ac9b3718d4a514eac7d2434/ebook.cpp#L6) | Сначала строится базовый Book, затем url_. Порядок задаётся языком: база раньше членов; члены — в порядке объявления. |
| [10](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/61b74cf8e99e47ca3ac9b3718d4a514eac7d2434/ebook.cpp#L10) | Возвращается самостоятельная копия URL. Можно хранить результат после уничтожения Ebook. |
| [12–14](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/61b74cf8e99e47ca3ac9b3718d4a514eac7d2434/ebook.cpp#L12) | Печатается Starting download и URL. Это демонстрация интерфейса; сетевого запроса, скачивания файла и проверки URL здесь нет. |
| [16–18](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/61b74cf8e99e47ca3ac9b3718d4a514eac7d2434/ebook.cpp#L16) | Квалифицированный `Book::description()` явно вызывает базовую реализацию, предотвращая рекурсию. Потом дописывается URL. |
| [20–22](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/61b74cf8e99e47ca3ac9b3718d4a514eac7d2434/ebook.cpp#L20) | Проверка передана базовому сеттеру, предусловие не усилено. std::move разрешает перемещение параметра, а не перемещает Ebook. |

<details>
<summary>Полный исходник с номерами строк</summary>

```text
  1 | #include "ebook.h"
  2 |
  3 | #include <iostream>
  4 | #include <utility>
  5 |
  6 | Ebook::Ebook(std::string title, std::string author, int year, int pages,
  7 |              std::string url)
  8 |     : Book(std::move(title), std::move(author), year, pages), url_(std::move(url)) {}
  9 |
 10 | std::string Ebook::url() const { return url_; }
 11 |
 12 | void Ebook::download() const {
 13 |     std::cout << "Starting download: " << url_ << '\n';
 14 | }
 15 |
 16 | std::string Ebook::description() const {
 17 |     return Book::description() + " [URL: " + url_ + "]";
 18 | }
 19 |
 20 | void Ebook::updateTitle(std::string new_title) {
 21 |     Book::updateTitle(std::move(new_title));
 22 | }
```

</details>

### `main.cpp`

[Открыть исходник](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/61b74cf8e99e47ca3ac9b3718d4a514eac7d2434/main.cpp).

| Строки | Что происходит и зачем |
|---|---|
| [1–5](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/61b74cf8e99e47ca3ac9b3718d4a514eac7d2434/main.cpp#L1) | Подключены вывод, исключение и оба класса. |
| [7–9](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/61b74cf8e99e47ca3ac9b3718d4a514eac7d2434/main.cpp#L7) | Клиент получает const Book&. Книга не копируется, виртуальный вызов учитывает исходный динамический тип. |
| [11–14](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/61b74cf8e99e47ca3ac9b3718d4a514eac7d2434/main.cpp#L11) | Локальные Book и Ebook имеют автоматическое время хранения. При выходе из main уничтожаются без delete. |
| [16–21](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/61b74cf8e99e47ca3ac9b3718d4a514eac7d2434/main.cpp#L16) | Один print_description работает для двух типов; затем демонстрируются собственные методы наследника. |
| [23–24](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/61b74cf8e99e47ca3ac9b3718d4a514eac7d2434/main.cpp#L23) | Непустое новое название принимается; в описании видны новые данные. |
| [26–30](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/61b74cf8e99e47ca3ac9b3718d4a514eac7d2434/main.cpp#L26) | Пустое название даёт исключение; catch по const-ссылке сохраняет тип и не копирует исключение. what() возвращает сообщение. |
| [32–33](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/61b74cf8e99e47ca3ac9b3718d4a514eac7d2434/main.cpp#L32) | Нулевой код завершения означает успешное завершение демонстрации. |

<details>
<summary>Полный исходник с номерами строк</summary>

```text
  1 | #include <iostream>
  2 | #include <stdexcept>
  3 |
  4 | #include "Book.h"
  5 | #include "ebook.h"
  6 |
  7 | void print_description(const Book& book) {
  8 |     std::cout << book.description() << '\n';
  9 | }
 10 |
 11 | int main() {
 12 |     const std::string ebook_url = "http://example.com/1984";
 13 |     Book book("1984", "George Orwell", 1949, 328);
 14 |     Ebook ebook("1984", "George Orwell", 1949, 328, ebook_url);
 15 |
 16 |     std::cout << "Book: ";
 17 |     print_description(book);
 18 |     std::cout << "Ebook through Book reference: ";
 19 |     print_description(ebook);
 20 |     std::cout << "URL: " << ebook.url() << '\n';
 21 |     ebook.download();
 22 |
 23 |     ebook.updateTitle("Nineteen Eighty-Four");
 24 |     std::cout << "Updated ebook: " << ebook.description() << '\n';
 25 |
 26 |     try {
 27 |         ebook.updateTitle("");
 28 |     } catch (const std::invalid_argument& error) {
 29 |         std::cout << "Invalid title rejected: " << error.what() << '\n';
 30 |     }
 31 |
 32 |     return 0;
 33 | }
```

</details>
<a id="section-4"></a>

## 4. Что происходит под капотом

### Виртуальный вызов шаг за шагом

```cpp
Ebook ebook("1984", "George Orwell", 1949, 328, "url");
const Book& ref = ebook;
std::string description = ref.description();
```

1. Компилятор знает статический тип выражения `ref`: `const Book`.
2. Объект в памяти имеет динамический тип `Ebook`; ссылка не создала новый `Book`.
3. Для виртуального метода выбирается финальное переопределение — `Ebook::description()`.
4. Оно явно вызывает базовое описание и дописывает URL.
5. Результат — новая строка, а не ссылка на временный текст.

Распространённая реализация использует скрытый указатель на таблицу виртуальных функций (vptr/vtable). Таблица связывает слот `description` с нужной функцией. Это полезная модель, но C++ не предписывает конкретное расположение таблицы и размер объекта. Оптимизатор может устранить косвенный вызов, если определит фактический тип. Нельзя считать, что любой `virtual` обязательно приводит ровно к одному дополнительному обращению к памяти в итоговом машинном коде.

При конструировании базовой части виртуальный вызов не «перескакивает» к ещё не построенному наследнику. Аналогично при разрушении действуют ограничения текущей стадии разрушения. В этой реализации конструктор не вызывает description(), но правило полезно для защиты.

### Где здесь копирование и перемещение

`std::move(title)` — приведение выражения к категории, разрешающей перемещение. Это не самостоятельная пересылка байтов и не гарантия отсутствия копий.

В Ebook параметры title и author перемещаются в параметры конструктора Book. Однако Book инициализирует поля через `title_(title)` и `author_(author)`: именованные параметры — lvalue, поэтому на этом этапе строки **копируются**. Перемещение URL непосредственно в url_ может сэкономить отдельную копию. Детали маленьких строк зависят от реализации `std::string`.

`isValidData` тоже принимает строки по значению, поэтому валидатор может дополнительно копировать их. Возможное улучшение — `const std::string&`, но в данном разборе исходники сохранены.

### Время жизни возвращённой ссылки

```cpp
const std::string& title = book.title();
```

Ссылка пригодна, пока соответствующее поле книги существует. После уничтожения book она висячая. Сеттер изменяет содержимое того же строкового поля; ранее полученный `c_str()` или итератор строки при этом может стать недействительным. Для независимого сохранения использовать `std::string title = book.title();`.

### Срезка и отсутствие виртуального деструктора

```cpp
Book sliced = ebook;        // остаётся только часть Book
const Book& view = ebook;   // сохраняется связь с полным Ebook
```

Копия sliced больше не Ebook: в ней нет url_, её виртуальное описание — Book::description(). Наследование не превращает копирование по значению в полиморфное клонирование.

В текущем Book **нет виртуального деструктора**. Поэтому следующий пример недопустим и его не надо запускать:

```cpp
Book* p = new Ebook("1984", "Orwell", 1949, 328, "url");
// delete p; // неопределённое поведение в текущем классе Book
```

Для проектирования полиморфно удаляемой базы обычно нужен `virtual ~Book() = default;`. При этом даже `std::unique_ptr<Book>` не исправит невиртуальный деструктор автоматически. В демонстрации реальные локальные объекты уничтожаются по своим типам, поэтому такого удаления нет. Это ограничение кода, а не уже реализованный приём.

<a id="section-5"></a>

## 5. Принципы и паттерны без натяжек

| Принцип/приём | Где есть | Граница применимости |
|---|---|---|
| Инкапсуляция | Private-поля и валидируемые сеттеры | Геттер не должен выдавать неконстантную ссылку для обхода проверок |
| LSP | Общие предусловия и сохранение базовых сведений | Наследник не должен неожиданно запрещать допустимые действия |
| OCP | print_description не меняется для нового подтипа | Только если клиент использует виртуальный контракт |
| DRY | Ebook использует Book::description и Book::updateTitle | Базовая логика не скопирована второй раз |
| RAII | Строки и локальные объекты освобождают ресурсы автоматически | Ручное полиморфное delete всё ещё требует правильного деструктора |
| Rule of Zero | Нет ручного владения памятью и специальных copy/move | Для полиморфной базы вопрос деструктора нужно решить отдельно |
| SRP — частично | Book хранит валидное состояние книги | Ebook одновременно описывает данные и печатает сообщение download; это учебное упрощение |

Здесь есть **подтипный полиморфизм**, но нет оснований называть код полноценными Factory, Observer, Singleton, Decorator или Strategy. Ebook расширяет тип наследованием; классический Decorator оборачивает объект через композицию. Интерфейс `Book` также не является чисто абстрактным: у него есть состояние и реализации.

<a id="section-6"></a>

## 6. Тесты и их ограничения

`tests.cpp`: строки 9–20 — счётчик ошибок, check и шаблон проверки исключений; 23–31 — конструирование и точные строки описания; 33–43 — виртуальный вызов через базовые ссылки, изменение названия и сохранение данных при ошибке; 45–50 — перехват cout через ostringstream; 52–54 — итог и код завершения.

Переназначение `std::cout.rdbuf()` направляет вывод в строковый буфер, а не запускает скачивание. После вызова возвращается исходный буфер. В этом коротком тесте нет защиты восстановления буфера при неожиданном исключении между переназначением и восстановлением; для более общего тестового кода пригоден RAII-объект восстановления.

Тесты не доказывают корректность всех входов и не проверяют безопасное удаление Ebook через Book*. Проверка непустого названия не проверяет URL: строка URL здесь не валидируется.

<a id="section-7"></a>

## 7. Вопросы для защиты

**Почему нельзя просто сделать все поля protected?** Так наследник сможет записать невалидное значение в обход проверки; private сохраняет контроль у базы.

**Зачем override, если virtual уже у базы?** virtual включает динамическую диспетчеризацию; override заставляет компилятор проверить, что новое объявление действительно переопределяет метод.

**Почему функция принимает const Book&, а не Book?** Ссылка не копирует и не срезает наследника; const не разрешает менять книгу через этот параметр.

**Почему Book::description() внутри наследника не вызывает наследника ещё раз?** Явная квалификация именем класса выбирает базовую реализацию и подавляет виртуальный выбор для данного вызова.

**Что будет с updateTitle("1984")?** В текущей реализации успешно обновит и Book, и Ebook; ограничение минимум пять символов было бы усилением предусловия.

**Чем const-метод отличается от отсутствия побочных эффектов?** Он ограничивает изменения обычных полей данного объекта через this. Он может печатать в cout, как download().

**Есть ли реальная загрузка файла?** Нет, только сообщение в стандартный вывод.

**Почему повторный checkout не меняет результат?** Это присваивание фиксированного false; для операции F выполняется F(F(state)) = F(state).

<a id="section-8"></a>

## 8. Сборка

```bash
g++ -std=c++17 -Wall -Wextra -pedantic Book.cpp ebook.cpp main.cpp -o practice_demo
./practice_demo
g++ -std=c++17 -Wall -Wextra -pedantic Book.cpp ebook.cpp tests.cpp -o practice_tests
./practice_tests
```

Регистр Book.cpp важен на файловых системах, различающих регистр. main.cpp и tests.cpp содержат разные main и собираются отдельно. GitHub Actions выполняет те же этапы в workflow practice-five.yml.

Справка о гарантиях виртуальных функций: [cppreference: virtual](https://en.cppreference.com/w/cpp/language/virtual.html). Пояснения выше применены к конкретным исходникам этой ветки; схема vtable описывает распространённую реализацию, а не обязательный формат памяти.

<a id="section-9"></a>

## Приложение: разбор тестового файла и автоматической проверки

### `tests.cpp`

[Открыть исходник](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/61b74cf8e99e47ca3ac9b3718d4a514eac7d2434/tests.cpp).

| Строки | Что происходит и зачем |
|---|---|
| [1–7](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/61b74cf8e99e47ca3ac9b3718d4a514eac7d2434/tests.cpp#L1) | Заголовки и оба предметных класса. |
| [9–20](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/61b74cf8e99e47ca3ac9b3718d4a514eac7d2434/tests.cpp#L9) | Безымянное namespace, failures, check и шаблон проверки invalid_argument. Он вызывает переданную функцию и проверяет именно тип исключения. |
| [22–31](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/61b74cf8e99e47ca3ac9b3718d4a514eac7d2434/tests.cpp#L22) | Создание Book/Ebook и точное сравнение описаний и URL. |
| [33–43](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/61b74cf8e99e47ca3ac9b3718d4a514eac7d2434/tests.cpp#L33) | Проверки через базовые ссылки, виртуальность, корректный сеттер и сохранение названия после отклонения пустой строки. |
| [45–50](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/61b74cf8e99e47ca3ac9b3718d4a514eac7d2434/tests.cpp#L45) | Стандартный вывод временно направлен в строковый буфер, после вызова восстановлен; затем проверено присутствие URL. |
| [52–55](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/61b74cf8e99e47ca3ac9b3718d4a514eac7d2434/tests.cpp#L52) | Общее сообщение и код 0/1 для автоматизации. |

<details>
<summary>Полный исходник с номерами строк</summary>

```text
  1 | #include <iostream>
  2 | #include <sstream>
  3 | #include <stdexcept>
  4 | #include <string>
  5 |
  6 | #include "Book.h"
  7 | #include "ebook.h"
  8 |
  9 | namespace {
 10 | int failures = 0;
 11 | void check(bool condition, const std::string& name) {
 12 |     std::cout << (condition ? "[PASS] " : "[FAIL] ") << name << '\n';
 13 |     if (!condition) ++failures;
 14 | }
 15 | template <typename Function>
 16 | bool throwsInvalidArgument(Function action) {
 17 |     try { action(); } catch (const std::invalid_argument&) { return true; }
 18 |     return false;
 19 | }
 20 | }
 21 |
 22 | int main() {
 23 |     const std::string url = "http://example.com/1984";
 24 |     Book book("1984", "George Orwell", 1949, 328);
 25 |     Ebook ebook("1984", "George Orwell", 1949, 328, url);
 26 |
 27 |     check(book.description() == "1984 by George Orwell (1949)",
 28 |           "Book description keeps base information");
 29 |     check(ebook.url() == url, "Ebook stores and returns its URL");
 30 |     check(ebook.description() == "1984 by George Orwell (1949) [URL: " + url + "]",
 31 |           "Ebook description extends the Book description");
 32 |
 33 |     const Book& base_view = ebook;
 34 |     check(base_view.description() == ebook.description(),
 35 |           "virtual description dispatch works through Book reference");
 36 |     Book& mutable_base_view = ebook;
 37 |     mutable_base_view.updateTitle("Nineteen Eighty-Four");
 38 |     check(ebook.title() == "Nineteen Eighty-Four" &&
 39 |           mutable_base_view.description().find("Nineteen Eighty-Four") == 0,
 40 |           "polymorphic title update preserves the Book contract");
 41 |     check(throwsInvalidArgument([&] { mutable_base_view.updateTitle(""); }),
 42 |           "empty title is rejected through Book reference");
 43 |     check(ebook.title() == "Nineteen Eighty-Four", "failed update leaves title unchanged");
 44 |
 45 |     std::ostringstream download_output;
 46 |     std::streambuf* original_output = std::cout.rdbuf(download_output.rdbuf());
 47 |     ebook.download();
 48 |     std::cout.rdbuf(original_output);
 49 |     check(download_output.str().find(url) != std::string::npos,
 50 |           "download reports the ebook URL");
 51 |
 52 |     if (failures == 0) std::cout << "All tests passed.\n";
 53 |     else std::cout << failures << " test(s) failed.\n";
 54 |     return failures == 0 ? 0 : 1;
 55 | }
```

</details>

### `.github/workflows/practice-five.yml`

[Открыть исходник](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/61b74cf8e99e47ca3ac9b3718d4a514eac7d2434/.github/workflows/practice-five.yml).

| Строки | Что происходит и зачем |
|---|---|
| [1–8](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/61b74cf8e99e47ca3ac9b3718d4a514eac7d2434/.github/workflows/practice-five.yml#L1) | Имя workflow и события: push/PR ограничены этой веткой, workflow_dispatch позволяет ручной запуск. |
| [10–14](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/61b74cf8e99e47ca3ac9b3718d4a514eac7d2434/.github/workflows/practice-five.yml#L10) | Job работает на ubuntu-latest; checkout скачивает состояние проверяемого коммита. |
| [15–18](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/61b74cf8e99e47ca3ac9b3718d4a514eac7d2434/.github/workflows/practice-five.yml#L15) | Сначала собирается демонстрационная программа и показывается её вывод. |
| [19–20](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/61b74cf8e99e47ca3ac9b3718d4a514eac7d2434/.github/workflows/practice-five.yml#L19) | Тесты собираются отдельно, чтобы в исполняемом файле был только один main. |
| [21–26](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/61b74cf8e99e47ca3ac9b3718d4a514eac7d2434/.github/workflows/practice-five.yml#L21) | Bash pipefail сохраняет ошибку тестов в конвейере с tee; вывод пишется в файл и проверяется итоговая строка успеха. |

<details>
<summary>Полный исходник с номерами строк</summary>

```text
  1 | name: Practice five
  2 |
  3 | on:
  4 |   push:
  5 |     branches: [Practice_five]
  6 |   pull_request:
  7 |     branches: [Practice_five]
  8 |   workflow_dispatch:
  9 |
 10 | jobs:
 11 |   build-test-and-demo:
 12 |     runs-on: ubuntu-latest
 13 |     steps:
 14 |       - uses: actions/checkout@v4
 15 |       - name: Build demonstration
 16 |         run: g++ -std=c++17 -Wall -Wextra -pedantic Book.cpp ebook.cpp main.cpp -o practice_demo
 17 |       - name: Show demonstration output
 18 |         run: ./practice_demo
 19 |       - name: Build tests
 20 |         run: g++ -std=c++17 -Wall -Wextra -pedantic Book.cpp ebook.cpp tests.cpp -o practice_tests
 21 |       - name: Run tests and show results
 22 |         shell: bash
 23 |         run: |
 24 |           set -o pipefail
 25 |           ./practice_tests | tee test-output.txt
 26 |           grep -Fq "All tests passed." test-output.txt
```

</details>
