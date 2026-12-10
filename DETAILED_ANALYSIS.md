# Практическая №6: подробный разбор — математический вектор, формулы и перегрузка операторов

Это учебный разбор **существующей реализации** из ветки [`Practice_six`](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/tree/Practice_six). Исходный код не изменён. Указанные номера строк относятся к коммиту [`0797a7a`](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/tree/0797a7ac71576031d1ded7ccc59129e549fcfce8); при будущих изменениях ориентируйтесь также на имена функций.

Как читать: сначала общая идея и формулы, затем таблицы разбора по строкам и раскрываемые листинги, после них — поведение во время исполнения, принципы проектирования, ограничения и вопросы для защиты. Примеры улучшений помечены отдельно и не выдаются за уже реализованный код. Общие сведения о синтаксисе, памяти и сборке: [справочник C++](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/main/CPP_REFERENCE.md).

## Содержание

- [1. Что такое Vector2D и чем он отличается от std::vector](#section-1)
- [2. Формулы с выводом и числовыми примерами](#section-2)
- [3. Как читать объявления](#section-3)
- [4. Разбор исходников по строкам](#section-4)
- [5. Самая неочевидная перегрузка: scale](#section-5)
- [6. Точность double и семантика сравнения](#section-6)
- [7. Что происходит в памяти](#section-7)
- [8. Принципы проектирования](#section-8)
- [9. Тесты и вопросы для защиты](#section-9)
- [10. Сборка](#section-10)
- [Приложение: разбор тестового файла и автоматической проверки](#section-11)

<a id="section-1"></a>

## 1. Что такое Vector2D и чем он отличается от std::vector

`Vector2D` — написанный нами тип для **двумерного математического вектора**. Он хранит две координаты double, x и y. `std::vector<T>` из практических №8–9 — стандартный динамический контейнер произвольного числа объектов. Его имя не означает, что он автоматически умеет находить геометрическую длину, складывать координаты или вычислять площадь.

```text
Vector2D(3, 4)          математический объект: две компоненты
std::vector<Book>      контейнер: последовательность книг
std::vector<Vector2D>  контейнер многих математических векторов
```

Вектор можно понимать как направленное перемещение, независимое от начальной точки. Для удобства его рисуют от начала координат O(0,0) к точке P(x,y).

```text
 y
 4             P(3,4)
 |           / |
 |         /   | 4
 |       /     |
 0  O----------+------ x
         3
```

### Как найти вектор по двум точкам

Если начало A(x₁,y₁), конец B(x₂,y₂), то:

```text
AB = B − A = (x₂ − x₁, y₂ − y₁)
```

Например, A(2,1), B(5,5): AB = (5−2, 5−1) = (3,4). Вектор BA = (−3,−4) направлен обратно. В текущем классе нет отдельного типа Point и конструктора по двум точкам: эти вычисления показаны как математическое объяснение.

<a id="section-2"></a>

## 2. Формулы с выводом и числовыми примерами

### Длина — евклидова норма

По теореме Пифагора x и y — катеты прямоугольного треугольника, длина вектора — гипотенуза:

```text
L² = x² + y²
L = √(x² + y²)
```

Для (3,4): L² = 9 + 16 = 25, L = 5. Для (−3,4) длина тоже 5: квадрат убирает знак координаты. Для (0,0) длина 0, направление не определено.

Код `std::sqrt(x_ * x_ + y_ * y_)` повторяет формулу. В C++ `^` — побитовое XOR для целых, а не возведение в степень; `x ^ 2` здесь неправильно. Для квадрата удобнее x*x, чем общее `std::pow(x, 2)`.

Длина вектора AB совпадает с расстоянием между A и B:

```text
d(A,B) = √((x₂−x₁)² + (y₂−y₁)²)
```

### Сложение и вычитание

```text
(x₁,y₁) + (x₂,y₂) = (x₁+x₂, y₁+y₂)
(x₁,y₁) − (x₂,y₂) = (x₁−x₂, y₁−y₂)
−(x,y) = (−x,−y)
```

В main: (3,4)+(1,2)=(4,6), (3,4)−(1,2)=(2,2). Геометрически сложение — последовательное выполнение двух перемещений, правило треугольника/параллелограмма. Вычитание — прибавление противоположного вектора.

### Масштабирование

```text
k·(x,y) = (kx,ky)
|(kx,ky)| = |k|·√(x²+y²)
```

При k>1 вектор удлиняется, 0<k<1 укорачивается, k<0 меняет направление на противоположное и масштабирует длину по |k|, k=0 даёт нулевой вектор. При k=−2 для (3,4) получаем (−6,−8), длина 10.

`scale(fx,fy)` делает разные масштабы осей: (x,y)→(fx·x,fy·y). Для (2,3) и (2,4) результат (4,12). Обычно такое преобразование меняет и направление; нельзя писать, что длина всегда умножилась на один общий коэффициент.

### Деление на скаляр

```text
(x,y)/k = (x/k,y/k), k ≠ 0
```

Для (3,4)/2 = (1.5,2). Реализация отклоняет ровно нулевой делитель, включая −0.0. Очень маленькое ненулевое значение не отклоняется и может дать огромный результат.

### Нормализация, скалярное произведение и угол — справочные расширения

Этих методов в исходнике **нет**, но они помогают понимать векторы:

```text
единичный вектор: u = v/|v|, только если |v| ≠ 0
для (3,4): u = (0.6,0.8), |u| = 1
скалярное произведение: a·b = ax·bx + ay·by
cos θ = (a·b)/(|a|·|b|), если обе длины ненулевые
θ = arccos(cos θ)
```

Для a=(1,0), b=(0,1): a·b=0, θ=90°. Для вычислений с double значение cos θ перед arccos иногда ограничивают диапазоном [−1,1], чтобы округление не дало недопустимый аргумент. Это отдельный возможный метод, не смысл реализованного `operator*`: у нас `*` означает только умножение на число.

<a id="section-3"></a>

## 3. Как читать объявления

```cpp
Vector2D operator+(const Vector2D& other) const;
```

- Vector2D перед именем — тип результата: новая сумма;
- operator+ — функция, вызываемая записью a+b;
- const Vector2D& other — второй операнд без копии и без права изменения;
- const после скобок — левый операнд тоже не меняется;
- неявный параметр this указывает на левый объект.

`a + b` по смыслу вызывает `a.operator+(b)`. Но `2.0 * a` нельзя реализовать методом double, поэтому нужен свободный оператор с числом первым параметром.

<a id="section-4"></a>

## 4. Разбор исходников по строкам

### `vector2d.h`

[Открыть исходник](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/0797a7ac71576031d1ded7ccc59129e549fcfce8/vector2d.h).

| Строки | Что происходит и зачем |
|---|---|
| [1–4](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/0797a7ac71576031d1ded7ccc59129e549fcfce8/vector2d.h#L1) | Include guard и iostream. В заголовке нет потоковых объявлений, поэтому iostream здесь избыточен; это не ошибка поведения. |
| [6–8](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/0797a7ac71576031d1ded7ccc59129e549fcfce8/vector2d.h#L6) | Класс и конструктор с аргументами по умолчанию. Vector2D() даёт (0,0), Vector2D(2) — (2,0). Конструктор не explicit: возможны неявные преобразования из числа. |
| [10–12](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/0797a7ac71576031d1ded7ccc59129e549fcfce8/vector2d.h#L10) | Чтение x, y и длины. Все методы const, поэтому доступны у const Vector2D. |
| [14–16](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/0797a7ac71576031d1ded7ccc59129e549fcfce8/vector2d.h#L14) | Три перегрузки scale. Две одноаргументные различаются const-квалификатором, а не только типом результата; это разрешено. |
| [18–23](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/0797a7ac71576031d1ded7ccc59129e549fcfce8/vector2d.h#L18) | Шесть сравнений: в этой задаче сравниваются длины, а не равенство координат и направлений. |
| [25–28](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/0797a7ac71576031d1ded7ccc59129e549fcfce8/vector2d.h#L25) | Арифметика возвращает новое значение и не меняет левый операнд. |
| [29–31](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/0797a7ac71576031d1ded7ccc59129e549fcfce8/vector2d.h#L29) | += и -= меняют объект и возвращают ссылку на него. Унарный минус не принимает второго вектора. |
| [33](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/0797a7ac71576031d1ded7ccc59129e549fcfce8/vector2d.h#L33) | Friend разрешает конкретному свободному оператору доступ к private-полям. Он не становится методом класса. |
| [35–38](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/0797a7ac71576031d1ded7ccc59129e549fcfce8/vector2d.h#L35) | Два double — полное собственное состояние; нет динамического массива и ручного new. |
| [40–42](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/0797a7ac71576031d1ded7ccc59129e549fcfce8/vector2d.h#L40) | Свободный оператор объявлен также на уровне пространства имён. Заголовочная защита заканчивается. |

<details>
<summary>Полный исходник с номерами строк</summary>

```text
  1 | #ifndef VECTOR2D_H
  2 | #define VECTOR2D_H
  3 |
  4 | #include <iostream>
  5 |
  6 | class Vector2D {
  7 | public:
  8 |     Vector2D(double x = 0.0, double y = 0.0);
  9 |
 10 |     double x() const;
 11 |     double y() const;
 12 |     double length() const;
 13 |
 14 |     Vector2D scale(double factor) const;
 15 |     Vector2D scale(double fx, double fy) const;
 16 |     void scale(double factor);
 17 |
 18 |     bool operator==(const Vector2D& other) const;
 19 |     bool operator!=(const Vector2D& other) const;
 20 |     bool operator<(const Vector2D& other) const;
 21 |     bool operator>(const Vector2D& other) const;
 22 |     bool operator<=(const Vector2D& other) const;
 23 |     bool operator>=(const Vector2D& other) const;
 24 |
 25 |     Vector2D operator+(const Vector2D& other) const;
 26 |     Vector2D operator-(const Vector2D& other) const;
 27 |     Vector2D operator*(double factor) const;
 28 |     Vector2D operator/(double factor) const;
 29 |     Vector2D& operator+=(const Vector2D& other);
 30 |     Vector2D& operator-=(const Vector2D& other);
 31 |     Vector2D operator-() const;
 32 |
 33 |     friend Vector2D operator*(double factor, const Vector2D& v);
 34 |
 35 | private:
 36 |     double x_;
 37 |     double y_;
 38 | };
 39 |
 40 | Vector2D operator*(double factor, const Vector2D& v);
 41 |
 42 | #endif // VECTOR2D_H
```

</details>

### `vector2d.cpp`

[Открыть исходник](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/0797a7ac71576031d1ded7ccc59129e549fcfce8/vector2d.cpp).

| Строки | Что происходит и зачем |
|---|---|
| [1–6](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/0797a7ac71576031d1ded7ccc59129e549fcfce8/vector2d.cpp#L1) | Заголовки sqrt и invalid_argument; список инициализации устанавливает две координаты. |
| [8–13](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/0797a7ac71576031d1ded7ccc59129e549fcfce8/vector2d.cpp#L8) | Геттеры и вычисление евклидовой нормы. Каждый вызов length вычисляет формулу заново, кэша нет. |
| [15–17](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/0797a7ac71576031d1ded7ccc59129e549fcfce8/vector2d.cpp#L15) | Const-версия scale создаёт новый Vector2D, исходные координаты остаются прежними. |
| [19–21](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/0797a7ac71576031d1ded7ccc59129e549fcfce8/vector2d.cpp#L19) | Два коэффициента задают независимое растяжение по x и y. |
| [23–26](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/0797a7ac71576031d1ded7ccc59129e549fcfce8/vector2d.cpp#L23) | Неконстантная scale меняет поля через *= и ничего не возвращает. |
| [28–30](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/0797a7ac71576031d1ded7ccc59129e549fcfce8/vector2d.cpp#L28) | Равенство — точное == вычисленных длин. Векторы (3,4) и (0,5) считаются равными по условию этой работы. |
| [32–34](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/0797a7ac71576031d1ded7ccc59129e549fcfce8/vector2d.cpp#L32) | != выражено отрицанием ==: одна смысловая точка определения равенства. |
| [36–38](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/0797a7ac71576031d1ded7ccc59129e549fcfce8/vector2d.cpp#L36) | < сравнивает длины; координаты напрямую не сопоставляются. |
| [40–42](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/0797a7ac71576031d1ded7ccc59129e549fcfce8/vector2d.cpp#L40) | a>b вычисляется как b<a; *this — текущий объект, разыменованный указатель this. |
| [44–50](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/0797a7ac71576031d1ded7ccc59129e549fcfce8/vector2d.cpp#L44) | <= и >= получаются отрицанием противоположного строгого сравнения. Есть ограничение для NaN, разобранное ниже. |
| [52–58](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/0797a7ac71576031d1ded7ccc59129e549fcfce8/vector2d.cpp#L52) | Сумма и разность создаются покоординатно; можно читать private-поля другого экземпляра того же класса. |
| [60–62](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/0797a7ac71576031d1ded7ccc59129e549fcfce8/vector2d.cpp#L60) | Умножение справа: каждая координата умножается на factor. |
| [64–69](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/0797a7ac71576031d1ded7ccc59129e549fcfce8/vector2d.cpp#L64) | До деления проверяется ноль, при нуле выбрасывается исключение; исходный объект не меняется. |
| [71–75](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/0797a7ac71576031d1ded7ccc59129e549fcfce8/vector2d.cpp#L71) | += обновляет обе компоненты и возвращает *this как Vector2D&. Цепочка использует тот же объект. |
| [77–81](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/0797a7ac71576031d1ded7ccc59129e549fcfce8/vector2d.cpp#L77) | -= аналогично вычитает и возвращает ссылку; *this не создаёт копию сам по себе. |
| [83–85](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/0797a7ac71576031d1ded7ccc59129e549fcfce8/vector2d.cpp#L83) | Унарный минус создаёт противоположный вектор. |
| [87–89](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/0797a7ac71576031d1ded7ccc59129e549fcfce8/vector2d.cpp#L87) | Свободное умножение использует friend-доступ к x_ и y_. Его можно было бы делегировать v*factor для устранения дублирования. |

<details>
<summary>Полный исходник с номерами строк</summary>

```text
  1 | #include "vector2d.h"
  2 |
  3 | #include <cmath>
  4 | #include <stdexcept>
  5 |
  6 | Vector2D::Vector2D(double x, double y) : x_(x), y_(y) {}
  7 |
  8 | double Vector2D::x() const { return x_; }
  9 | double Vector2D::y() const { return y_; }
 10 |
 11 | double Vector2D::length() const {
 12 |     return std::sqrt(x_ * x_ + y_ * y_);
 13 | }
 14 |
 15 | Vector2D Vector2D::scale(double factor) const {
 16 |     return Vector2D(x_ * factor, y_ * factor);
 17 | }
 18 |
 19 | Vector2D Vector2D::scale(double fx, double fy) const {
 20 |     return Vector2D(x_ * fx, y_ * fy);
 21 | }
 22 |
 23 | void Vector2D::scale(double factor) {
 24 |     x_ *= factor;
 25 |     y_ *= factor;
 26 | }
 27 |
 28 | bool Vector2D::operator==(const Vector2D& other) const {
 29 |     return length() == other.length();
 30 | }
 31 |
 32 | bool Vector2D::operator!=(const Vector2D& other) const {
 33 |     return !(*this == other);
 34 | }
 35 |
 36 | bool Vector2D::operator<(const Vector2D& other) const {
 37 |     return length() < other.length();
 38 | }
 39 |
 40 | bool Vector2D::operator>(const Vector2D& other) const {
 41 |     return other < *this;
 42 | }
 43 |
 44 | bool Vector2D::operator<=(const Vector2D& other) const {
 45 |     return !(other < *this);
 46 | }
 47 |
 48 | bool Vector2D::operator>=(const Vector2D& other) const {
 49 |     return !(*this < other);
 50 | }
 51 |
 52 | Vector2D Vector2D::operator+(const Vector2D& other) const {
 53 |     return Vector2D(x_ + other.x_, y_ + other.y_);
 54 | }
 55 |
 56 | Vector2D Vector2D::operator-(const Vector2D& other) const {
 57 |     return Vector2D(x_ - other.x_, y_ - other.y_);
 58 | }
 59 |
 60 | Vector2D Vector2D::operator*(double factor) const {
 61 |     return Vector2D(x_ * factor, y_ * factor);
 62 | }
 63 |
 64 | Vector2D Vector2D::operator/(double factor) const {
 65 |     if (factor == 0.0) {
 66 |         throw std::invalid_argument("Cannot divide a vector by zero");
 67 |     }
 68 |     return Vector2D(x_ / factor, y_ / factor);
 69 | }
 70 |
 71 | Vector2D& Vector2D::operator+=(const Vector2D& other) {
 72 |     x_ += other.x_;
 73 |     y_ += other.y_;
 74 |     return *this;
 75 | }
 76 |
 77 | Vector2D& Vector2D::operator-=(const Vector2D& other) {
 78 |     x_ -= other.x_;
 79 |     y_ -= other.y_;
 80 |     return *this;
 81 | }
 82 |
 83 | Vector2D Vector2D::operator-() const {
 84 |     return Vector2D(-x_, -y_);
 85 | }
 86 |
 87 | Vector2D operator*(double factor, const Vector2D& v) {
 88 |     return Vector2D(v.x_ * factor, v.y_ * factor);
 89 | }
```

</details>

### `main.cpp`

[Открыть исходник](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/0797a7ac71576031d1ded7ccc59129e549fcfce8/main.cpp).

| Строки | Что происходит и зачем |
|---|---|
| [1–11](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/0797a7ac71576031d1ded7ccc59129e549fcfce8/main.cpp#L1) | Заголовки и локальный помощник check: печатает PASS/FAIL и возвращает bool. Безымянное namespace даёт внутреннюю связь. |
| [13–17](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/0797a7ac71576031d1ded7ccc59129e549fcfce8/main.cpp#L13) | hasCoordinates проверяет абсолютные отклонения координат от ожидаемых с epsilon=1e-9. |
| [19–23](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/0797a7ac71576031d1ded7ccc59129e549fcfce8/main.cpp#L19) | printVector принимает вектор по const-ссылке и печатает координаты без копирования. |
| [25–32](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/0797a7ac71576031d1ded7ccc59129e549fcfce8/main.cpp#L25) | Создан (3,4), длина проверена как 5 с допуском. Локальный all_passed накапливает результат. |
| [33–46](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/0797a7ac71576031d1ded7ccc59129e549fcfce8/main.cpp#L33) | Const-ссылка выбирает возвращающую scale; двухаргументная версия тоже возвращает новое значение, последняя одноаргументная меняет scaled. |
| [48–63](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/0797a7ac71576031d1ded7ccc59129e549fcfce8/main.cpp#L48) | Проверяются все шесть сравнений на длинах 5 и 10. boolalpha меняет текст вывода bool на true/false. |
| [65–76](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/0797a7ac71576031d1ded7ccc59129e549fcfce8/main.cpp#L65) | Вывод и проверки сумм, разности, произведения, деления и унарного минуса. |
| [78–84](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/0797a7ac71576031d1ded7ccc59129e549fcfce8/main.cpp#L78) | Копия accumulated изменяется через += и -=, исходный const left сохранён. |
| [86–92](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/0797a7ac71576031d1ded7ccc59129e549fcfce8/main.cpp#L86) | Проверяется совпадение координат результатов left*2 и 2*left, а не только == по длине. |
| [94–104](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/0797a7ac71576031d1ded7ccc59129e549fcfce8/main.cpp#L94) | Деление на ноль должно бросить invalid_argument; если не бросило, check(false) фиксирует ошибку. В конце печатается итог и возвращается 0 либо 1. |

<details>
<summary>Полный исходник с номерами строк</summary>

```text
  1 | #include <cmath>
  2 | #include <iostream>
  3 | #include <stdexcept>
  4 |
  5 | #include "vector2d.h"
  6 |
  7 | namespace {
  8 | bool check(bool condition, const char* message) {
  9 |     std::cout << (condition ? "[PASS] " : "[FAIL] ") << message << '\n';
 10 |     return condition;
 11 | }
 12 |
 13 | bool hasCoordinates(const Vector2D& v, double expected_x, double expected_y) {
 14 |     constexpr double epsilon = 1e-9;
 15 |     return std::abs(v.x() - expected_x) < epsilon &&
 16 |            std::abs(v.y() - expected_y) < epsilon;
 17 | }
 18 |
 19 | void printVector(const char* label, const Vector2D& v) {
 20 |     std::cout << label << " = (" << v.x() << ", " << v.y() << ")\n";
 21 | }
 22 | } // namespace
 23 |
 24 | int main() {
 25 |     bool all_passed = true;
 26 |
 27 |     const Vector2D basic(3.0, 4.0);
 28 |     printVector("v", basic);
 29 |     std::cout << "length = " << basic.length() << "\n\n";
 30 |     all_passed &= check(std::abs(basic.length() - 5.0) < 1e-9,
 31 |                         "length uses the Euclidean norm");
 32 |
 33 |     Vector2D scaled(2.0, 3.0);
 34 |     const Vector2D& const_scaled = scaled;
 35 |     const Vector2D returned_scale = const_scaled.scale(2.0);
 36 |     const Vector2D axis_scale = scaled.scale(2.0, 4.0);
 37 |     scaled.scale(2.0);
 38 |     printVector("scale(factor), returns", returned_scale);
 39 |     printVector("scale(fx, fy)", axis_scale);
 40 |     printVector("scale(factor), in place", scaled);
 41 |     all_passed &= check(hasCoordinates(returned_scale, 4.0, 6.0),
 42 |                         "non-mutating scale(factor)");
 43 |     all_passed &= check(hasCoordinates(axis_scale, 4.0, 12.0),
 44 |                         "non-mutating scale(fx, fy)");
 45 |     all_passed &= check(hasCoordinates(scaled, 4.0, 6.0),
 46 |                         "in-place scale(factor)");
 47 |
 48 |     const Vector2D short_vector(3.0, 4.0);
 49 |     const Vector2D same_length(0.0, 5.0);
 50 |     const Vector2D long_vector(6.0, 8.0);
 51 |     std::cout << std::boolalpha << "\nComparisons by length:\n"
 52 |               << "short == same: " << (short_vector == same_length) << '\n'
 53 |               << "short != long: " << (short_vector != long_vector) << '\n'
 54 |               << "short < long: " << (short_vector < long_vector) << '\n'
 55 |               << "long > short: " << (long_vector > short_vector) << '\n'
 56 |               << "short <= same: " << (short_vector <= same_length) << '\n'
 57 |               << "long >= short: " << (long_vector >= short_vector) << '\n';
 58 |     all_passed &= check(short_vector == same_length, "operator== compares lengths");
 59 |     all_passed &= check(short_vector != long_vector, "operator!= compares lengths");
 60 |     all_passed &= check(short_vector < long_vector, "operator< compares lengths");
 61 |     all_passed &= check(long_vector > short_vector, "operator> compares lengths");
 62 |     all_passed &= check(short_vector <= same_length, "operator<= compares lengths");
 63 |     all_passed &= check(long_vector >= short_vector, "operator>= compares lengths");
 64 |
 65 |     const Vector2D left(3.0, 4.0);
 66 |     const Vector2D right(1.0, 2.0);
 67 |     printVector("left + right", left + right);
 68 |     printVector("left - right", left - right);
 69 |     printVector("left * 2", left * 2.0);
 70 |     printVector("left / 2", left / 2.0);
 71 |     printVector("-left", -left);
 72 |     all_passed &= check(hasCoordinates(left + right, 4.0, 6.0), "operator+");
 73 |     all_passed &= check(hasCoordinates(left - right, 2.0, 2.0), "operator-");
 74 |     all_passed &= check(hasCoordinates(left * 2.0, 6.0, 8.0), "operator*");
 75 |     all_passed &= check(hasCoordinates(left / 2.0, 1.5, 2.0), "operator/");
 76 |     all_passed &= check(hasCoordinates(-left, -3.0, -4.0), "unary operator-");
 77 |
 78 |     Vector2D accumulated = left;
 79 |     accumulated += right;
 80 |     printVector("left after += right", accumulated);
 81 |     all_passed &= check(hasCoordinates(accumulated, 4.0, 6.0), "operator+=");
 82 |     accumulated -= right;
 83 |     printVector("then after -= right", accumulated);
 84 |     all_passed &= check(hasCoordinates(accumulated, 3.0, 4.0), "operator-=");
 85 |
 86 |     const Vector2D member_product = left * 2.0;
 87 |     const Vector2D symmetric_product = 2.0 * left;
 88 |     printVector("left * 2", member_product);
 89 |     printVector("2 * left", symmetric_product);
 90 |     all_passed &= check(hasCoordinates(member_product, symmetric_product.x(),
 91 |                                        symmetric_product.y()),
 92 |                         "scalar multiplication works in both operand orders");
 93 |
 94 |     try {
 95 |         (void)(left / 0.0);
 96 |         all_passed &= check(false, "division by zero throws invalid_argument");
 97 |     } catch (const std::invalid_argument& error) {
 98 |         std::cout << "Division by zero rejected: " << error.what() << '\n';
 99 |         all_passed &= check(true, "division by zero throws invalid_argument");
100 |     }
101 |
102 |     std::cout << (all_passed ? "\nAll checks passed.\n" : "\nSome checks failed.\n");
103 |     return all_passed ? 0 : 1;
104 | }
```

</details>
<a id="section-5"></a>

## 5. Самая неочевидная перегрузка: scale

```cpp
Vector2D value(2, 3);
const Vector2D& view = value;
Vector2D copy = view.scale(2); // const-версия: copy=(4,6), value=(2,3)
value.scale(2);               // обычная версия: value=(4,6)
```

Возвращаемый тип сам по себе не используется для выбора перегрузки. Поэтому `Vector2D result = value.scale(2);` не заставит компилятор выбрать версию, возвращающую Vector2D: для неконстантного value предпочтительна неконстантная перегрузка, возвращающая void. Получится ошибка использования void.

Решение в задании — const-ссылка на тот же объект. Возможный более явный дизайн нового API: назвать методы `scaled()` и `scaleInPlace()`, чтобы намерение было видно в имени. Текущая перегрузка полезна для изучения разрешения перегрузок, но не обязана быть лучшим интерфейсом любого проекта.

### Почему += возвращает ссылку, а + — значение

```cpp
a += b;       // изменяет a
Vector2D c = a + b; // создаёт c, a не меняется
(a += b) += c;     // обе операции меняют a
```

Из + нельзя возвращать ссылку на локально созданную сумму: после выхода из функции она уничтожится. Возврат значения безопасен; для маленького объекта из двух double копирование недорого, а компилятор часто устраняет промежуточные копии. В C++17 прямой возврат `Vector2D(...)` использует гарантированное устранение соответствующего промежуточного копирования.

<a id="section-6"></a>

## 6. Точность double и семантика сравнения

### Точное равенство не означает математическое равенство

Double хранит конечное множество двоичных приближений. Большинство десятичных дробей не представляется точно. Поэтому близкие результаты разных цепочек вычислений могут не пройти точное `==`.

В исходном операторе == сравнение **точное**, а в тестовом hasCoordinates используется epsilon. Это разные политики, и разбор не заменяет одну другой незаметно.

Типичная проверка для численных тестов:

```text
|a−b| ≤ absolute_tolerance + relative_tolerance·max(|a|,|b|)
```

Абсолютная часть полезна около нуля, относительная — для больших величин. Но «почти равно» с допуском может быть нетранзитивно: a≈b и b≈c ещё не гарантирует a≈c. Такое отношение нельзя механически вставлять в компаратор std::sort или ключи упорядоченного контейнера.

### Равенство только длин — намеренное ограничение модели

Для a=(3,4), b=(0,5): `a==b` истинно, хотя направления и координаты различны. Более того, равенство по длине не согласовано с обычной арифметикой значений:

```text
|a|=|b|=5
c=(1,0)
|a+c|=√32, |b+c|=√26
следовательно a+c и b+c уже не «равны» по данному operator==
```

Это учебное сравнение модулей, а не полноценная взаимозаменяемость геометрических векторов. Для другого проекта разумно иметь отдельный `sameLength()` и координатное равенство, но такое изменение поменяло бы заданную семантику.

### Переполнение, NaN и бесконечность

Конструктор не проверяет `std::isfinite`. Выражение x*x может переполниться даже тогда, когда более аккуратно вычисленная длина ещё представима. Возможное улучшение для нормы — `std::hypot(x_, y_)`, уменьшающее риск промежуточного переполнения/исчезновения малых значений.

NaN — специальное значение «не число». Для него обычные `<`, `>` и `==` возвращают false. Поэтому реализованное `!(a<b)` не всегда совпадает с математическим a≥b: при NaN отрицание false даёт true. Для контейнерной сортировки произвольные NaN также могут нарушить требование строгого слабого порядка. Учебные примеры используют обычные конечные координаты.

<a id="section-7"></a>

## 7. Что происходит в памяти

Объект содержит два поля double. Методы не дублируются внутри каждого экземпляра. Невиртуальные функции работают с адресом this и конкретными полями. Размер часто равен двум double, но гарантии точного количества байт в этом разборе не предполагаются: возможны требования выравнивания.

Vector2D здесь не владеет выделенным массивом, не вызывает new, не хранит указатели на компоненты. Копирование копирует координаты; автоматические специальные функции компилятора достаточны — это пример Rule of Zero.

В `operator+=(const Vector2D& other)` безопасен случай `a += a`: сначала x складывается с исходным x, затем y с исходным y, компоненты не зависят друг от друга. Аналогично `a -= a` даёт нулевые компоненты для обычных конечных чисел.

Сложность каждой отдельной операции O(1): число компонент фиксировано. Это не утверждение, что sqrt, сложение и вывод текста одинаково быстры; O(1) означает независимость числа шагов от некоторого растущего размера входа.

<a id="section-8"></a>

## 8. Принципы проектирования

| Приём | Как применяется | Почему полезен |
|---|---|---|
| Инкапсуляция | Координаты private, чтение через getters | Внутреннее представление не меняют случайно |
| Const-correctness | Чтение и новая арифметика const | Компилятор защищает исходные значения |
| Value semantics | +, −, *, / возвращают значения | Выражения похожи на математические |
| DRY | Четыре сравнения выражены через == и < | Меньше независимых правил сравнения |
| Rule of Zero | Нет ручного ресурса и специальных copy/move | Меньше ошибок владения |
| Симметрия интерфейса | Есть v*k и k*v | Удобство записи привычной математики |
| Узкий friend-доступ | Только один свободный оператор | Не открывается доступ ко всем полям всем клиентам |

Перегрузка операторов не является самостоятельным GoF-паттерном. В этой работе нет наследования, виртуальной диспетчеризации или фабрики. Friend — механизм доступа языка, не нарушение инкапсуляции по определению; важен объём выданного доступа.

<a id="section-9"></a>

## 9. Тесты и вопросы для защиты

`tests.cpp` проверяет длину, все версии scale, сравнения, координатные результаты арифметики, возвращённую ссылку +=/−= и исключение деления на ноль. Для проверки арифметики важно сравнивать компоненты: оператор == по длине мог бы пропустить ошибку направления.

В main накопление `all_passed &= check(...)` отличается от `all_passed = all_passed && check(...)`: побитовая составная операция над bool вычисляет очередной check даже после первой неудачи, поэтому выводятся все результаты.

**Почему длина (−3,−4) тоже 5?** Квадраты координат положительны; длина не кодирует направление.

**Почему нельзя перегрузить только тип результата scale?** Он не различает сигнатуры перегрузок; здесь различает const-квалификатор метода.

**Что такое this и *this?** this — указатель на текущий объект, *this — сам объект как выражение lvalue.

**Почему friend нужен свободному умножению, но не member +?** Член класса уже имеет доступ к private-полям любых объектов того же класса; свободная функция без friend такого права не имеет.

**Можно ли обойтись без friend?** Да, использовать getters или вернуть v*factor из свободного оператора.

**Почему сравнение с нулём в делителе точное?** Проверяется именно запрет деления на математический ноль; ненулевые малые коэффициенты допустимы заданным контрактом.

**Что означает −v?** Противоположный вектор; длина сохраняется, направление меняется на обратное.

**Делает ли + выделение массива?** Нет, создаёт фиксированный объект с двумя компонентами.

<a id="section-10"></a>

## 10. Сборка

```bash
g++ -std=c++17 -Wall -Wextra -pedantic vector2d.cpp main.cpp -o practice_demo
./practice_demo
g++ -std=c++17 -Wall -Wextra -pedantic vector2d.cpp tests.cpp -o practice_tests
./practice_tests
```

Для защиты полезно самостоятельно вычислить длину (5,12)=13, сумму (2,−1)+(−3,4)=(−1,3), результат −2·(2,−1)=(−4,2) и нормализацию (5,12)→(5/13,12/13).

<a id="section-11"></a>

## Приложение: разбор тестового файла и автоматической проверки

### `tests.cpp`

[Открыть исходник](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/0797a7ac71576031d1ded7ccc59129e549fcfce8/tests.cpp).

| Строки | Что происходит и зачем |
|---|---|
| [1–5](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/0797a7ac71576031d1ded7ccc59129e549fcfce8/tests.cpp#L1) | Численные функции, поток, исключения и Vector2D. |
| [7–17](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/0797a7ac71576031d1ded7ccc59129e549fcfce8/tests.cpp#L7) | Локальный счётчик, check и координатное сравнение с абсолютным допуском. |
| [19–28](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/0797a7ac71576031d1ded7ccc59129e549fcfce8/tests.cpp#L19) | Длина и три версии scale; const-ссылка специально выбирает возвращающую одноаргументную версию. |
| [30–37](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/0797a7ac71576031d1ded7ccc59129e549fcfce8/tests.cpp#L30) | Сравнение длин 5 и 10 всеми шестью операторами. |
| [39–45](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/0797a7ac71576031d1ded7ccc59129e549fcfce8/tests.cpp#L39) | Проверены координаты результатов арифметики, а не только их длины. |
| [47–53](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/0797a7ac71576031d1ded7ccc59129e549fcfce8/tests.cpp#L47) | Адрес возвращённой ссылки должен совпасть с адресом accumulated, что проверяет смысл += и -=. |
| [55–57](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/0797a7ac71576031d1ded7ccc59129e549fcfce8/tests.cpp#L55) | Деление на ноль должно дать invalid_argument, иначе тест не проходит. |
| [59–62](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/0797a7ac71576031d1ded7ccc59129e549fcfce8/tests.cpp#L59) | Итоговый текст и ненулевой код при сбое. |

<details>
<summary>Полный исходник с номерами строк</summary>

```text
  1 | #include <cmath>
  2 | #include <iostream>
  3 | #include <stdexcept>
  4 |
  5 | #include "vector2d.h"
  6 |
  7 | namespace {
  8 | int failures = 0;
  9 | void check(bool condition, const char* name) {
 10 |     std::cout << (condition ? "[PASS] " : "[FAIL] ") << name << '\n';
 11 |     if (!condition) ++failures;
 12 | }
 13 | bool hasCoordinates(const Vector2D& value, double x, double y) {
 14 |     constexpr double epsilon = 1e-9;
 15 |     return std::abs(value.x() - x) < epsilon && std::abs(value.y() - y) < epsilon;
 16 | }
 17 | }
 18 |
 19 | int main() {
 20 |     const Vector2D vector(3.0, 4.0);
 21 |     check(std::abs(vector.length() - 5.0) < 1e-9, "Euclidean length");
 22 |
 23 |     Vector2D scaled(2.0, 3.0);
 24 |     const Vector2D& const_scaled = scaled;
 25 |     check(hasCoordinates(const_scaled.scale(2.0), 4.0, 6.0), "const scale returns a new vector");
 26 |     check(hasCoordinates(scaled.scale(2.0, 4.0), 4.0, 12.0), "axis scale returns a new vector");
 27 |     scaled.scale(3.0);
 28 |     check(hasCoordinates(scaled, 6.0, 9.0), "non-const scale changes the current vector");
 29 |
 30 |     const Vector2D equal_length(0.0, 5.0);
 31 |     const Vector2D longer(6.0, 8.0);
 32 |     check(vector == equal_length, "operator== compares lengths");
 33 |     check(vector != longer, "operator!= compares lengths");
 34 |     check(vector < longer, "operator< compares lengths");
 35 |     check(longer > vector, "operator> compares lengths");
 36 |     check(vector <= equal_length, "operator<= compares lengths");
 37 |     check(longer >= vector, "operator>= compares lengths");
 38 |
 39 |     const Vector2D other(1.0, 2.0);
 40 |     check(hasCoordinates(vector + other, 4.0, 6.0), "operator+");
 41 |     check(hasCoordinates(vector - other, 2.0, 2.0), "operator-");
 42 |     check(hasCoordinates(vector * 2.0, 6.0, 8.0), "member operator*");
 43 |     check(hasCoordinates(2.0 * vector, 6.0, 8.0), "friend operator* supports scalar on the left");
 44 |     check(hasCoordinates(vector / 2.0, 1.5, 2.0), "operator/");
 45 |     check(hasCoordinates(-vector, -3.0, -4.0), "unary operator-");
 46 |
 47 |     Vector2D accumulated = vector;
 48 |     Vector2D& plus_result = (accumulated += other);
 49 |     check(&plus_result == &accumulated && hasCoordinates(accumulated, 4.0, 6.0),
 50 |           "operator+= mutates and returns a reference");
 51 |     Vector2D& minus_result = (accumulated -= other);
 52 |     check(&minus_result == &accumulated && hasCoordinates(accumulated, 3.0, 4.0),
 53 |           "operator-= mutates and returns a reference");
 54 |
 55 |     bool division_threw = false;
 56 |     try { (void)(vector / 0.0); } catch (const std::invalid_argument&) { division_threw = true; }
 57 |     check(division_threw, "division by zero throws invalid_argument");
 58 |
 59 |     if (failures == 0) std::cout << "All tests passed.\n";
 60 |     else std::cout << failures << " test(s) failed.\n";
 61 |     return failures == 0 ? 0 : 1;
 62 | }
```

</details>

### `.github/workflows/practice-six.yml`

[Открыть исходник](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/0797a7ac71576031d1ded7ccc59129e549fcfce8/.github/workflows/practice-six.yml).

| Строки | Что происходит и зачем |
|---|---|
| [1–8](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/0797a7ac71576031d1ded7ccc59129e549fcfce8/.github/workflows/practice-six.yml#L1) | Имя workflow и события: push/PR ограничены этой веткой, workflow_dispatch позволяет ручной запуск. |
| [10–14](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/0797a7ac71576031d1ded7ccc59129e549fcfce8/.github/workflows/practice-six.yml#L10) | Job работает на ubuntu-latest; checkout скачивает состояние проверяемого коммита. |
| [15–18](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/0797a7ac71576031d1ded7ccc59129e549fcfce8/.github/workflows/practice-six.yml#L15) | Сначала собирается демонстрационная программа и показывается её вывод. |
| [19–20](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/0797a7ac71576031d1ded7ccc59129e549fcfce8/.github/workflows/practice-six.yml#L19) | Тесты собираются отдельно, чтобы в исполняемом файле был только один main. |
| [21–26](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/0797a7ac71576031d1ded7ccc59129e549fcfce8/.github/workflows/practice-six.yml#L21) | Bash pipefail сохраняет ошибку тестов в конвейере с tee; вывод пишется в файл и проверяется итоговая строка успеха. |

<details>
<summary>Полный исходник с номерами строк</summary>

```text
  1 | name: Practice six
  2 |
  3 | on:
  4 |   push:
  5 |     branches: [Practice_six]
  6 |   pull_request:
  7 |     branches: [Practice_six]
  8 |   workflow_dispatch:
  9 |
 10 | jobs:
 11 |   build-test-and-demo:
 12 |     runs-on: ubuntu-latest
 13 |     steps:
 14 |       - uses: actions/checkout@v4
 15 |       - name: Build demonstration
 16 |         run: g++ -std=c++17 -Wall -Wextra -pedantic vector2d.cpp main.cpp -o practice_demo
 17 |       - name: Show demonstration output
 18 |         run: ./practice_demo
 19 |       - name: Build tests
 20 |         run: g++ -std=c++17 -Wall -Wextra -pedantic vector2d.cpp tests.cpp -o practice_tests
 21 |       - name: Run tests and show results
 22 |         shell: bash
 23 |         run: |
 24 |           set -o pipefail
 25 |           ./practice_tests | tee test-output.txt
 26 |           grep -Fq "All tests passed." test-output.txt
```

</details>
