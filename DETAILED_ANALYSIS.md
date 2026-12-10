# Практическая №7: подробный разбор — потоки, 3D-векторы, абстрактные фигуры и деструкторы

Это учебный разбор **существующей реализации** из ветки [`Practice_seven`](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/tree/Practice_seven). Исходный код не изменён. Указанные номера строк относятся к коммиту [`841461f`](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/tree/841461fb1ba10ae44c922cfd3a30e2b635c6d633); при будущих изменениях ориентируйтесь также на имена функций.

Как читать: сначала общая идея и формулы, затем таблицы разбора по строкам и раскрываемые листинги, после них — поведение во время исполнения, принципы проектирования, ограничения и вопросы для защиты. Примеры улучшений помечены отдельно и не выдаются за уже реализованный код. Общие сведения о синтаксисе, памяти и сборке: [справочник C++](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/main/CPP_REFERENCE.md).

## Содержание

- [1. Две независимые иерархии](#section-1)
- [2. Формулы для 2D и 3D](#section-2)
- [3. Формулы фигур: смысл и проверка](#section-3)
- [4. Разбор всех исходных классов](#section-4)
- [5. Цепочка виртуальных вызовов](#section-5)
- [6. Потоки: важная разница между << и to_string](#section-6)
- [7. Время жизни и безопасное удаление](#section-7)
- [8. Принципы, удачные решения и ограничения](#section-8)
- [9. Вопросы для защиты](#section-9)
- [10. Сборка](#section-10)

<a id="section-1"></a>

## 1. Две независимые иерархии

```text
Vector2D ── public ──> Vector3D
  x,y                   базовые x,y + z
  virtual length        override length
  virtual describe      override describe

Shape (абстрактный интерфейс)
  ├─ Circle
  ├─ Rectangle
  └─ Triangle
```

Стрелка в первой строке означает расширение базы производным типом, а не перемещение данных. Иерархия фигур никак не наследуется от Vector2D. В программе они показывают похожий механизм виртуальных вызовов на разных предметных моделях.

В №6 были многочисленные арифметические операторы Vector2D; в ветке №7 класс заново представлен с более узким интерфейсом для вывода и полиморфизма. Нельзя обещать, что все операции шестой работы автоматически присутствуют в этой ветке.

<a id="section-2"></a>

## 2. Формулы для 2D и 3D

Для v=(x,y): `|v| = √(x²+y²)`. Для w=(x,y,z):

```text
длина проекции на XY: r = √(x²+y²)
пространственная длина: L = √(r²+z²) = √(x²+y²+z²)
```

Это два последовательных применения теоремы Пифагора. Для Vector3D(1,2,2): L=√(1+4+4)=3. Проекция на плоскость XY имеет длину √5≈2.236. Если вызов через Vector2D* вернул бы √5, потерялась бы пространственная компонента. Виртуальная length() позволяет получить именно 3.

По точкам A(x₁,y₁,z₁) и B(x₂,y₂,z₂) пространственный вектор AB=(x₂−x₁,y₂−y₁,z₂−z₁), расстояние — его длина. В этой реализации нет отдельного метода для двух точек: это справочная формула.

<a id="section-3"></a>

## 3. Формулы фигур: смысл и проверка

### Круг

Для радиуса r>0:

```text
площадь S = πr²
длина окружности P = 2πr
```

При r=5: S=25π≈78.539816, P=10π≈31.415927. В классе имя perimeter унифицирует интерфейс фигур: для круга это длина окружности. r — радиус, не диаметр; диаметр d=2r. Удвоение радиуса увеличивает площадь в 4 раза, периметр в 2 раза.

### Прямоугольник

Для сторон w>0, h>0:

```text
S = w·h
P = 2(w+h)
```

Для w=4, h=6: S=24, P=20. Размерность площади — квадратные единицы, периметра — обычные единицы. В коде double не хранит информацию о физических единицах; согласованность сантиметров/метров — обязанность вызывающей стороны.

### Треугольник

Стороны a,b,c должны быть положительными и удовлетворять строгим неравенствам:

```text
a+b>c, a+c>b, b+c>a
```

При равенстве получается вырожденная фигура на одной прямой; в программе она запрещена. Для (1,2,3) срабатывает a+b<=c.

Периметр P=a+b+c; полупериметр p=P/2. Формула Герона:

```text
S = √(p(p−a)(p−b)(p−c))
```

Для (3,4,5): P=12, p=6, S=√(6·3·2·1)=6. Проверка через прямоугольный треугольник: S=(3·4)/2=6.

Почему формула правдоподобна: из S=ab·sin(C)/2 и закона косинусов cos(C)=(a²+b²−c²)/(2ab) получаем `16S² = 4a²b² − (a²+b²−c²)²`. Разложение даёт `(a+b+c)(−a+b+c)(a−b+c)(a+b−c) = 16p(p−a)(p−b)(p−c)`. После деления на 16 и извлечения корня получается Герон. Это объяснение формулы; код не вычисляет угол или косинус.

<a id="section-4"></a>

## 4. Разбор всех исходных классов

### `vector2d.h`

[Открыть исходник](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/841461fb1ba10ae44c922cfd3a30e2b635c6d633/vector2d.h).

| Строки | Что происходит и зачем |
|---|---|
| [1–5](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/841461fb1ba10ae44c922cfd3a30e2b635c6d633/vector2d.h#L1) | Защита заголовка; iosfwd предварительно объявляет потоковые типы, string нужен для строковых результатов. |
| [7–10](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/841461fb1ba10ae44c922cfd3a30e2b635c6d633/vector2d.h#L7) | Класс с координатами по умолчанию (0,0). В отличие от Shape, его можно непосредственно создавать. |
| [12–15](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/841461fb1ba10ae44c922cfd3a30e2b635c6d633/vector2d.h#L12) | Геттеры обычные, length и describe виртуальные. Сигнатуры const подходят и для константных ссылок. |
| [17](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/841461fb1ba10ae44c922cfd3a30e2b635c6d633/vector2d.h#L17) | Виртуальный деструктор с default: компилятор генерирует реализацию, но удаление через базовый указатель остаётся полиморфным. |
| [19–22](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/841461fb1ba10ae44c922cfd3a30e2b635c6d633/vector2d.h#L19) | Координаты private: Vector3D читает их через x() и y(), не обращается напрямую. |
| [24–26](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/841461fb1ba10ae44c922cfd3a30e2b635c6d633/vector2d.h#L24) | Свободные функции потокового и строкового представления. Они сами не виртуальные. |

<details>
<summary>Полный исходник с номерами строк</summary>

```text
  1 | #ifndef VECTOR2D_H
  2 | #define VECTOR2D_H
  3 |
  4 | #include <iosfwd>
  5 | #include <string>
  6 |
  7 | class Vector2D {
  8 | public:
  9 |     Vector2D(double x = 0.0, double y = 0.0);
 10 |
 11 |     double x() const;
 12 |     double y() const;
 13 |     virtual double length() const;
 14 |     virtual std::string describe() const;
 15 |
 16 |     virtual ~Vector2D() = default;
 17 |
 18 | private:
 19 |     double x_;
 20 |     double y_;
 21 | };
 22 |
 23 | std::ostream& operator<<(std::ostream& os, const Vector2D& vector);
 24 | std::string to_string(const Vector2D& vector);
 25 |
 26 | #endif // VECTOR2D_H
```

</details>

### `vector2d.cpp`

[Открыть исходник](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/841461fb1ba10ae44c922cfd3a30e2b635c6d633/vector2d.cpp).

| Строки | Что происходит и зачем |
|---|---|
| [1–8](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/841461fb1ba10ae44c922cfd3a30e2b635c6d633/vector2d.cpp#L1) | cmath для sqrt, iomanip для форматирования, sstream для строкового потока. Конструктор инициализирует два поля. |
| [10–16](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/841461fb1ba10ae44c922cfd3a30e2b635c6d633/vector2d.cpp#L10) | Геттеры возвращают значения координат. |
| [18–20](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/841461fb1ba10ae44c922cfd3a30e2b635c6d633/vector2d.cpp#L18) | 2D-длина по Пифагору; это базовая реализация виртуального метода. |
| [22–24](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/841461fb1ba10ae44c922cfd3a30e2b635c6d633/vector2d.cpp#L22) | Описание добавляет префикс 2D vector к строке to_string(*this). Разыменование this передаёт объект по ссылке. |
| [26–28](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/841461fb1ba10ae44c922cfd3a30e2b635c6d633/vector2d.cpp#L26) | Свободный << печатает x и y в переданный поток и возвращает его; настройки точности берёт из этого потока. |
| [30–35](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/841461fb1ba10ae44c922cfd3a30e2b635c6d633/vector2d.cpp#L30) | Создаётся отдельный ostringstream. В него явно устанавливаются fixed и точность 2, затем извлекается строка через str(). |

<details>
<summary>Полный исходник с номерами строк</summary>

```text
  1 | #include "vector2d.h"
  2 |
  3 | #include <cmath>
  4 | #include <iomanip>
  5 | #include <sstream>
  6 | #include <ostream>
  7 |
  8 | Vector2D::Vector2D(double x, double y) : x_(x), y_(y) {}
  9 |
 10 | double Vector2D::x() const {
 11 |     return x_;
 12 | }
 13 |
 14 | double Vector2D::y() const {
 15 |     return y_;
 16 | }
 17 |
 18 | double Vector2D::length() const {
 19 |     return std::sqrt(x_ * x_ + y_ * y_);
 20 | }
 21 |
 22 | std::string Vector2D::describe() const {
 23 |     return "2D vector " + to_string(*this);
 24 | }
 25 |
 26 | std::ostream& operator<<(std::ostream& os, const Vector2D& vector) {
 27 |     return os << '(' << vector.x() << ", " << vector.y() << ')';
 28 | }
 29 |
 30 | std::string to_string(const Vector2D& vector) {
 31 |     std::ostringstream stream;
 32 |     stream << std::fixed << std::setprecision(2)
 33 |            << '(' << vector.x() << ", " << vector.y() << ')';
 34 |     return stream.str();
 35 | }
```

</details>

### `vector3d.h`

[Открыть исходник](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/841461fb1ba10ae44c922cfd3a30e2b635c6d633/vector3d.h).

| Строки | Что происходит и зачем |
|---|---|
| [1–8](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/841461fb1ba10ae44c922cfd3a30e2b635c6d633/vector3d.h#L1) | Полная база подключена; public-наследование разрешает использовать Vector3D через Vector2D&/Vector2D*. |
| [9–13](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/841461fb1ba10ae44c922cfd3a30e2b635c6d633/vector3d.h#L9) | Конструктор принимает три координаты; getter z обычный, длина и описание переопределены с override. |
| [15–18](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/841461fb1ba10ae44c922cfd3a30e2b635c6d633/vector3d.h#L15) | Только z_ — собственное поле. Базовые x и y не дублируются. |

<details>
<summary>Полный исходник с номерами строк</summary>

```text
  1 | #ifndef VECTOR3D_H
  2 | #define VECTOR3D_H
  3 |
  4 | #include "vector2d.h"
  5 |
  6 | class Vector3D : public Vector2D {
  7 | public:
  8 |     Vector3D(double x = 0.0, double y = 0.0, double z = 0.0);
  9 |
 10 |     double z() const;
 11 |     double length() const override;
 12 |     std::string describe() const override;
 13 |
 14 | private:
 15 |     double z_;
 16 | };
 17 |
 18 | #endif // VECTOR3D_H
```

</details>

### `vector3d.cpp`

[Открыть исходник](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/841461fb1ba10ae44c922cfd3a30e2b635c6d633/vector3d.cpp).

| Строки | Что происходит и зачем |
|---|---|
| [1–7](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/841461fb1ba10ae44c922cfd3a30e2b635c6d633/vector3d.cpp#L1) | Сначала строится базовый Vector2D(x,y), затем z_. Порядок инициализации задаёт язык, а не оформление списка. |
| [9–11](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/841461fb1ba10ae44c922cfd3a30e2b635c6d633/vector3d.cpp#L9) | Возврат z по значению. |
| [13–15](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/841461fb1ba10ae44c922cfd3a30e2b635c6d633/vector3d.cpp#L13) | Для x и y вызываются публичные getters, для собственного z читается поле. Формула содержит все три квадрата. |
| [17–20](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/841461fb1ba10ae44c922cfd3a30e2b635c6d633/vector3d.cpp#L17) | Описание формируется через std::to_string, поэтому формат отличается от to_string(Vector2D): обычно видны шесть знаков после точки в C++17. |

<details>
<summary>Полный исходник с номерами строк</summary>

```text
  1 | #include "vector3d.h"
  2 |
  3 | #include <cmath>
  4 | #include <string>
  5 |
  6 | Vector3D::Vector3D(double x, double y, double z)
  7 |     : Vector2D(x, y), z_(z) {}
  8 |
  9 | double Vector3D::z() const {
 10 |     return z_;
 11 | }
 12 |
 13 | double Vector3D::length() const {
 14 |     return std::sqrt(x() * x() + y() * y() + z_ * z_);
 15 | }
 16 |
 17 | std::string Vector3D::describe() const {
 18 |     return "3D vector (" + std::to_string(x()) + ", " +
 19 |            std::to_string(y()) + ", " + std::to_string(z_) + ")";
 20 | }
```

</details>

### `shape.h`

[Открыть исходник](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/841461fb1ba10ae44c922cfd3a30e2b635c6d633/shape.h).

| Строки | Что происходит и зачем |
|---|---|
| [1–5](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/841461fb1ba10ae44c922cfd3a30e2b635c6d633/shape.h#L1) | iosfwd достаточно для объявления ostream&, string нужен для строк. |
| [7–9](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/841461fb1ba10ae44c922cfd3a30e2b635c6d633/shape.h#L7) | Абстрактная база с публичным виртуальным деструктором. Сам деструктор не чисто виртуальный. |
| [11–13](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/841461fb1ba10ae44c922cfd3a30e2b635c6d633/shape.h#L11) | Синтаксис =0 означает чисто виртуальные функции. Shape абстрактен и не может быть создан как отдельный объект. |
| [14](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/841461fb1ba10ae44c922cfd3a30e2b635c6d633/shape.h#L14) | У describe есть базовая реализация; наследники могут её использовать без переопределения. |
| [17–19](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/841461fb1ba10ae44c922cfd3a30e2b635c6d633/shape.h#L17) | Свободный operator<< работает с const Shape&, сохраняя динамический тип объекта. |

<details>
<summary>Полный исходник с номерами строк</summary>

```text
  1 | #ifndef SHAPE_H
  2 | #define SHAPE_H
  3 |
  4 | #include <iosfwd>
  5 | #include <string>
  6 |
  7 | class Shape {
  8 | public:
  9 |     virtual ~Shape() = default;
 10 |
 11 |     virtual double area() const = 0;
 12 |     virtual double perimeter() const = 0;
 13 |     virtual std::string name() const = 0;
 14 |     virtual std::string describe() const;
 15 | };
 16 |
 17 | std::ostream& operator<<(std::ostream& os, const Shape& shape);
 18 |
 19 | #endif // SHAPE_H
```

</details>

### `shape.cpp`

[Открыть исходник](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/841461fb1ba10ae44c922cfd3a30e2b635c6d633/shape.cpp).

| Строки | Что происходит и зачем |
|---|---|
| [1–3](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/841461fb1ba10ae44c922cfd3a30e2b635c6d633/shape.cpp#L1) | Для реальных операций вывода подключён ostream, не только его предварительное объявление. |
| [5–8](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/841461fb1ba10ae44c922cfd3a30e2b635c6d633/shape.cpp#L5) | Describe задаёт общую схему текста, вызывая name(), area(), perimeter(). Эти вызовы виртуальные и выбирают реализацию конкретной фигуры. |
| [10–12](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/841461fb1ba10ae44c922cfd3a30e2b635c6d633/shape.cpp#L10) | << делегирует описание объекту и возвращает поток, поэтому поддерживается цепочка вывода. |

<details>
<summary>Полный исходник с номерами строк</summary>

```text
  1 | #include "shape.h"
  2 |
  3 | #include <ostream>
  4 |
  5 | std::string Shape::describe() const {
  6 |     return name() + ": area = " + std::to_string(area()) +
  7 |            ", perimeter = " + std::to_string(perimeter());
  8 | }
  9 |
 10 | std::ostream& operator<<(std::ostream& os, const Shape& shape) {
 11 |     return os << shape.describe();
 12 | }
```

</details>

### `circle.h`

[Открыть исходник](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/841461fb1ba10ae44c922cfd3a30e2b635c6d633/circle.h).

| Строки | Что происходит и зачем |
|---|---|
| [1–8](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/841461fb1ba10ae44c922cfd3a30e2b635c6d633/circle.h#L1) | Наследование от Shape. explicit запрещает неявное превращение числа в Circle. |
| [9](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/841461fb1ba10ae44c922cfd3a30e2b635c6d633/circle.h#L9) | Деструктор наследника помечен override: компилятор проверяет виртуальность базового деструктора. |
| [11–13](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/841461fb1ba10ae44c922cfd3a30e2b635c6d633/circle.h#L11) | Реализованы все три чисто виртуальных метода, поэтому Circle конкретен. |
| [15–19](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/841461fb1ba10ae44c922cfd3a30e2b635c6d633/circle.h#L15) | Радиус закрыт и не имеет сеттера, который мог бы записать отрицательное значение после проверки. |

<details>
<summary>Полный исходник с номерами строк</summary>

```text
  1 | #ifndef CIRCLE_H
  2 | #define CIRCLE_H
  3 |
  4 | #include "shape.h"
  5 |
  6 | class Circle : public Shape {
  7 | public:
  8 |     explicit Circle(double radius);
  9 |     ~Circle() override;
 10 |
 11 |     double area() const override;
 12 |     double perimeter() const override;
 13 |     std::string name() const override;
 14 |
 15 | private:
 16 |     double radius_;
 17 | };
 18 |
 19 | #endif // CIRCLE_H
```

</details>

### `circle.cpp`

[Открыть исходник](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/841461fb1ba10ae44c922cfd3a30e2b635c6d633/circle.cpp).

| Строки | Что происходит и зачем |
|---|---|
| [1–10](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/841461fb1ba10ae44c922cfd3a30e2b635c6d633/circle.cpp#L1) | Заголовки и constexpr π в безымянном namespace. Константа локальна для единицы трансляции; cmath здесь фактически не используется. |
| [11–15](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/841461fb1ba10ae44c922cfd3a30e2b635c6d633/circle.cpp#L11) | Радиус инициализирован до проверки. При <=0 конструирование прерывается исключением. |
| [17–19](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/841461fb1ba10ae44c922cfd3a30e2b635c6d633/circle.cpp#L17) | Деструктор печатает диагностическое сообщение; он не освобождает вручную ресурсы фигуры, потому что таких ресурсов нет. |
| [21–23](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/841461fb1ba10ae44c922cfd3a30e2b635c6d633/circle.cpp#L21) | Площадь вычисляется π*r*r: умножение, а не XOR. |
| [25–27](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/841461fb1ba10ae44c922cfd3a30e2b635c6d633/circle.cpp#L25) | Периметр круга — 2πr. |
| [29–31](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/841461fb1ba10ae44c922cfd3a30e2b635c6d633/circle.cpp#L29) | name возвращает строку Circle для общего алгоритма описания. |

<details>
<summary>Полный исходник с номерами строк</summary>

```text
  1 | #include "circle.h"
  2 |
  3 | #include <cmath>
  4 | #include <iostream>
  5 | #include <stdexcept>
  6 |
  7 | namespace {
  8 | constexpr double kPi = 3.14159265358979323846;
  9 | }
 10 |
 11 | Circle::Circle(double radius) : radius_(radius) {
 12 |     if (radius_ <= 0.0) {
 13 |         throw std::invalid_argument("Radius must be greater than zero");
 14 |     }
 15 | }
 16 |
 17 | Circle::~Circle() {
 18 |     std::cout << "Circle destroyed\n";
 19 | }
 20 |
 21 | double Circle::area() const {
 22 |     return kPi * radius_ * radius_;
 23 | }
 24 |
 25 | double Circle::perimeter() const {
 26 |     return 2.0 * kPi * radius_;
 27 | }
 28 |
 29 | std::string Circle::name() const {
 30 |     return "Circle";
 31 | }
```

</details>

### `rectangle.h`

[Открыть исходник](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/841461fb1ba10ae44c922cfd3a30e2b635c6d633/rectangle.h).

| Строки | Что происходит и зачем |
|---|---|
| [1–8](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/841461fb1ba10ae44c922cfd3a30e2b635c6d633/rectangle.h#L1) | Прямоугольник наследует Shape; конструктор требует две стороны. |
| [10–12](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/841461fb1ba10ae44c922cfd3a30e2b635c6d633/rectangle.h#L10) | Три override закрывают абстрактный интерфейс. |
| [14–19](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/841461fb1ba10ae44c922cfd3a30e2b635c6d633/rectangle.h#L14) | Ширина и высота private; отдельный деструктор не нужен, унаследованная виртуальность сохраняется у неявного деструктора. |

<details>
<summary>Полный исходник с номерами строк</summary>

```text
  1 | #ifndef RECTANGLE_H
  2 | #define RECTANGLE_H
  3 |
  4 | #include "shape.h"
  5 |
  6 | class Rectangle : public Shape {
  7 | public:
  8 |     Rectangle(double width, double height);
  9 |
 10 |     double area() const override;
 11 |     double perimeter() const override;
 12 |     std::string name() const override;
 13 |
 14 | private:
 15 |     double width_;
 16 |     double height_;
 17 | };
 18 |
 19 | #endif // RECTANGLE_H
```

</details>

### `rectangle.cpp`

[Открыть исходник](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/841461fb1ba10ae44c922cfd3a30e2b635c6d633/rectangle.cpp).

| Строки | Что происходит и зачем |
|---|---|
| [1–10](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/841461fb1ba10ae44c922cfd3a30e2b635c6d633/rectangle.cpp#L1) | Создаются стороны, затем проверка \|\| отклоняет любую неположительную сторону. |
| [12–14](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/841461fb1ba10ae44c922cfd3a30e2b635c6d633/rectangle.cpp#L12) | Площадь — произведение сторон. |
| [16–18](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/841461fb1ba10ae44c922cfd3a30e2b635c6d633/rectangle.cpp#L16) | Периметр — удвоенная сумма сторон; скобки необходимы. |
| [20–22](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/841461fb1ba10ae44c922cfd3a30e2b635c6d633/rectangle.cpp#L20) | Имя фигуры используется общей реализацией describe(). |

<details>
<summary>Полный исходник с номерами строк</summary>

```text
  1 | #include "rectangle.h"
  2 |
  3 | #include <stdexcept>
  4 |
  5 | Rectangle::Rectangle(double width, double height)
  6 |     : width_(width), height_(height) {
  7 |     if (width_ <= 0.0 || height_ <= 0.0) {
  8 |         throw std::invalid_argument("Rectangle sides must be greater than zero");
  9 |     }
 10 | }
 11 |
 12 | double Rectangle::area() const {
 13 |     return width_ * height_;
 14 | }
 15 |
 16 | double Rectangle::perimeter() const {
 17 |     return 2.0 * (width_ + height_);
 18 | }
 19 |
 20 | std::string Rectangle::name() const {
 21 |     return "Rectangle";
 22 | }
```

</details>

### `triangle.h`

[Открыть исходник](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/841461fb1ba10ae44c922cfd3a30e2b635c6d633/triangle.h).

| Строки | Что происходит и зачем |
|---|---|
| [1–8](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/841461fb1ba10ae44c922cfd3a30e2b635c6d633/triangle.h#L1) | Треугольник наследует Shape, конструктор принимает три стороны. |
| [10–12](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/841461fb1ba10ae44c922cfd3a30e2b635c6d633/triangle.h#L10) | Площадь, периметр и имя переопределяют базовые методы. |
| [14–20](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/841461fb1ba10ae44c922cfd3a30e2b635c6d633/triangle.h#L14) | Три закрытых поля сохраняют проверенные значения сторон. |

<details>
<summary>Полный исходник с номерами строк</summary>

```text
  1 | #ifndef TRIANGLE_H
  2 | #define TRIANGLE_H
  3 |
  4 | #include "shape.h"
  5 |
  6 | class Triangle : public Shape {
  7 | public:
  8 |     Triangle(double a, double b, double c);
  9 |
 10 |     double area() const override;
 11 |     double perimeter() const override;
 12 |     std::string name() const override;
 13 |
 14 | private:
 15 |     double a_;
 16 |     double b_;
 17 |     double c_;
 18 | };
 19 |
 20 | #endif // TRIANGLE_H
```

</details>

### `triangle.cpp`

[Открыть исходник](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/841461fb1ba10ae44c922cfd3a30e2b635c6d633/triangle.cpp).

| Строки | Что происходит и зачем |
|---|---|
| [1–11](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/841461fb1ba10ae44c922cfd3a30e2b635c6d633/triangle.cpp#L1) | Заголовки и конструктор. Проверяются положительность и все три строгих неравенства треугольника, исключение не позволяет создать явно вырожденный треугольник. |
| [13–17](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/841461fb1ba10ae44c922cfd3a30e2b635c6d633/triangle.cpp#L13) | Полупериметр получен вызовом perimeter()/2.0. Формула Герона вычисляется через четыре множителя и sqrt. |
| [19–21](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/841461fb1ba10ae44c922cfd3a30e2b635c6d633/triangle.cpp#L19) | Периметр — сумма всех трёх сторон. |
| [23–25](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/841461fb1ba10ae44c922cfd3a30e2b635c6d633/triangle.cpp#L23) | Имя Triangle используется базовой схемой описания. |

<details>
<summary>Полный исходник с номерами строк</summary>

```text
  1 | #include "triangle.h"
  2 |
  3 | #include <cmath>
  4 | #include <stdexcept>
  5 |
  6 | Triangle::Triangle(double a, double b, double c) : a_(a), b_(b), c_(c) {
  7 |     if (a_ <= 0.0 || b_ <= 0.0 || c_ <= 0.0 ||
  8 |         a_ + b_ <= c_ || a_ + c_ <= b_ || b_ + c_ <= a_) {
  9 |         throw std::invalid_argument("Triangle sides must satisfy the triangle inequality");
 10 |     }
 11 | }
 12 |
 13 | double Triangle::area() const {
 14 |     const double semi_perimeter = perimeter() / 2.0;
 15 |     return std::sqrt(semi_perimeter * (semi_perimeter - a_) *
 16 |                      (semi_perimeter - b_) * (semi_perimeter - c_));
 17 | }
 18 |
 19 | double Triangle::perimeter() const {
 20 |     return a_ + b_ + c_;
 21 | }
 22 |
 23 | std::string Triangle::name() const {
 24 |     return "Triangle";
 25 | }
```

</details>

### `main.cpp`

[Открыть исходник](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/841461fb1ba10ae44c922cfd3a30e2b635c6d633/main.cpp).

| Строки | Что происходит и зачем |
|---|---|
| [1–9](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/841461fb1ba10ae44c922cfd3a30e2b635c6d633/main.cpp#L1) | Заголовки управления форматированием и всех конкретных типов. |
| [11–12](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/841461fb1ba10ae44c922cfd3a30e2b635c6d633/main.cpp#L11) | fixed/setprecision(2) меняют состояние cout: два знака после точки при выводе double непосредственно в этот поток. |
| [14–21](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/841461fb1ba10ae44c922cfd3a30e2b635c6d633/main.cpp#L14) | Показаны <<, цепочка << и строковый результат to_string. При заданном форматировании координаты выглядят одинаково. |
| [23–29](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/841461fb1ba10ae44c922cfd3a30e2b635c6d633/main.cpp#L23) | Массив Vector2D* содержит адреса локальных 2D и 3D объектов. В цикле методы виртуальные, поэтому 3D-вектор получает пространственную длину. |
| [31–38](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/841461fb1ba10ae44c922cfd3a30e2b635c6d633/main.cpp#L31) | Созданы три локальные фигуры; массив Shape* не владеет ими. << получает *shape, сохраняя динамический тип через const-ссылку. |
| [40–47](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/841461fb1ba10ae44c922cfd3a30e2b635c6d633/main.cpp#L40) | new Circle выделяет динамическую память, delete через Shape* вызывает сначала Circle::~Circle(), затем базовый деструктор. Catch обрабатывает invalid_argument. |
| [49–50](https://github.com/AKA-GID/stp_AGU_Kuznecov_Practice/blob/841461fb1ba10ae44c922cfd3a30e2b635c6d633/main.cpp#L49) | Возврат 0, затем автоматическое уничтожение локальных объектов в обратном порядке их создания. |

<details>
<summary>Полный исходник с номерами строк</summary>

```text
  1 | #include <iomanip>
  2 | #include <iostream>
  3 | #include <stdexcept>
  4 |
  5 | #include "circle.h"
  6 | #include "rectangle.h"
  7 | #include "triangle.h"
  8 | #include "vector2d.h"
  9 | #include "vector3d.h"
 10 |
 11 | int main() {
 12 |     std::cout << std::fixed << std::setprecision(2);
 13 |
 14 |     std::cout << "=== Vector output ===\n";
 15 |     Vector2D v1(3.0, 4.0);
 16 |     Vector2D v2(1.0, 2.0);
 17 |     std::cout << v1 << std::endl;
 18 |     std::cout << v2 << std::endl;
 19 |     std::cout << "v1 = " << v1 << ", v2 = " << v2 << std::endl;
 20 |     std::cout << "via to_string: " << to_string(v1) << std::endl;
 21 |     std::cout << "via operator<<: " << v1 << std::endl;
 22 |
 23 |     std::cout << "\n=== Vector polymorphism ===\n";
 24 |     Vector3D v3(1.0, 2.0, 2.0);
 25 |     Vector2D* vector_objects[] = {&v1, &v3};
 26 |     for (const Vector2D* vector : vector_objects) {
 27 |         std::cout << vector->describe() << "; length = "
 28 |                   << vector->length() << '\n';
 29 |     }
 30 |
 31 |     std::cout << "\n=== Shape polymorphism ===\n";
 32 |     Circle circle(5.0);
 33 |     Rectangle rectangle(4.0, 6.0);
 34 |     Triangle triangle(3.0, 4.0, 5.0);
 35 |     Shape* shapes[] = {&circle, &rectangle, &triangle};
 36 |     for (const Shape* shape : shapes) {
 37 |         std::cout << *shape << '\n';
 38 |     }
 39 |
 40 |     std::cout << "\n=== Virtual destructor ===\n";
 41 |     try {
 42 |         Shape* dynamic_circle = new Circle(2.0);
 43 |         delete dynamic_circle;
 44 |     } catch (const std::invalid_argument& error) {
 45 |         std::cerr << "Could not create shape: " << error.what() << '\n';
 46 |         return 1;
 47 |     }
 48 |
 49 |     return 0;
 50 | }
```

</details>
<a id="section-5"></a>

## 5. Цепочка виртуальных вызовов

Для `Shape* shape = &triangle; std::cout << *shape;`:

```text
operator<<(ostream&, const Shape&)
  → shape.describe()
    → Shape::describe() — Triangle не переопределяет этот метод
      → name()      → Triangle::name()
      → area()      → Triangle::area()
      → perimeter() → Triangle::perimeter()
```

Виртуальность работает и внутри метода базы. Чтобы получить площадь треугольника, не нужен switch по типу и ручной dynamic_cast. При добавлении нового Shape с реализацией трёх операций общая функция вывода продолжает работать.

Это близко к паттерну **Template Method**: базовый describe задаёт общую структуру, а виртуальные операции предоставляют переменные шаги. В классическом варианте шаблонный метод часто оставляют невиртуальным или final, чтобы сохранить порядок шагов. Здесь describe сам virtual, поэтому наследник может заменить всю схему; это учебный, менее строгий вариант приёма.

### Почему чисто виртуальный метод не означает «поля отсутствуют»

Абстрактный класс может иметь поля, конструктор, реализованные методы. Shape просто не хранит собственных данных и требует три операции. Нельзя создать `Shape s;`, зато можно объявить `Shape*`, `Shape&` и использовать их для существующих конкретных объектов.

`=0` в объявлении функции не присваивает функции числовое значение. Это специальный синтаксис чисто виртуального метода.

<a id="section-6"></a>

## 6. Потоки: важная разница между << и to_string

```cpp
std::cout << std::fixed << std::setprecision(2);
std::cout << vector;
```

Здесь свободный оператор для Vector2D выводит double непосредственно в cout и учитывает его настройки. Функция to_string(Vector2D) создаёт собственный строковый поток и самостоятельно устанавливает два знака. Она не читает настройки cout.

`Vector3D::describe()` и `Shape::describe()` используют std::to_string(double), а затем отдают **готовую строку**. Настройки cout не переформатируют цифры внутри строки. Поэтому строка площади может содержать `78.539816`, хотя рядом число, выведенное напрямую в cout, будет `78.54`.

Ещё одна тонкость: свободный `operator<<(ostream&, const Vector2D&)` не вызывает виртуальный describe(). Если передать ему Vector3D как Vector2D&, он напечатает только x и y — статически заданный формат базового оператора. Виртуальный метод length() при этом всё равно видит все три координаты. В main для полиморфного 3D-описания специально используется describe(). Возможное улучшение нового интерфейса — делегировать потоковый вывод виртуальному описанию, но это изменило бы текущий формат.

Пользовательская `to_string(const Vector2D&)` не добавляется в namespace std. Она найдена как свободная функция для нашего типа; `std::to_string(double)` — другая перегрузка в другом пространстве имён.

Возврат `std::ostream&` позволяет читать `cout << a << b` как `(cout << a) << b`: первый вызов возвращает тот же поток, второй продолжает писать в него. Поток не копируется и не уничтожается функцией.

<a id="section-7"></a>

## 7. Время жизни и безопасное удаление

Локальные circle, rectangle, triangle живут до выхода из области видимости main. Указатели в shapes — **наблюдатели**, а не владельцы. Вызывать `delete &circle` нельзя: circle не создан new.

Для динамического Circle:

1. new выделяет место и запускает конструкторы Shape → Circle;
2. Shape* хранит адрес базовой части полного объекта;
3. delete использует виртуальный деструктор, выбирает Circle::~Circle();
4. затем уничтожается базовая часть Shape;
5. динамическая память освобождается.

Без виртуального деструктора базы удаление такого наследника через базовый указатель — неопределённое поведение, а не гарантированно «просто не напечатается сообщение».

В демонстрации сообщение Circle destroyed появляется для динамического круга при delete и позже для локального circle при выходе из main. Это два разных экземпляра.

В прикладном коде владение можно выразить `std::unique_ptr<Shape>` и `std::make_unique<Circle>(2.0)`: освобождение произойдёт при выходе из области видимости, в том числе по исключению. Это справочный вариант; текущий main специально показывает явный delete для изучения виртуального деструктора.

<a id="section-8"></a>

## 8. Принципы, удачные решения и ограничения

| Принцип | В коде | Почему помогает |
|---|---|---|
| OCP | Общий вывод через Shape& | Новая фигура не требует переписывать оператор вывода |
| LSP — при согласованном контракте | Каждая фигура возвращает площадь, периметр и имя | Клиент не знает конкретный тип |
| DRY | Один Shape::describe | Общий формат не скопирован в три класса |
| Инкапсуляция | Размеры private, проверяются конструктором | После успешного создания обычные размеры допустимы |
| Программирование через абстракцию | Shape* в цикле | Клиент зависит от операций фигуры |
| Const-correctness | Вычисления и описание const | Чтение не изменяет геометрию |
| Полиморфное разрушение | virtual ~Shape и ~Vector2D | Удаление наследника через базу корректно |

Сам факт наличия Shape ещё не доказывает полноценное применение DIP во всей архитектуре: здесь нет отдельной системы высокоуровневых сервисов и внедрения зависимостей. Не нужны и не реализованы Factory, Visitor, Observer. Две иерархии показывают полиморфизм, а общий describe — приём Template Method.

### Где учебная реализация упрощена

- Проверки `value <= 0` не отклоняют NaN, а положительная бесконечность тоже проходит. Для общего численного API стоило бы отдельно проверить std::isfinite.
- Почти вырожденный треугольник и очень большие стороны чувствительны к округлению и переполнению. Математическая формула Герона не гарантирует одинаковую устойчивость всех способов её вычисления.
- `Vector3D : Vector2D` удобно демонстрирует механизм наследования, но спорно как универсальная математическая модель: некоторые операции над 2D-проекцией не описывают весь 3D-объект. Контракт нужно задавать явно.
- Печать из деструктора полезна для наблюдения, но обычно не является основной ответственностью геометрического класса.
- Здесь нет отдельного tests.cpp и workflow GitHub Actions. Обычная успешная демонстрация не заменяет полный набор тестов. Обзор репозитория не должен утверждать обратное.

<a id="section-9"></a>

## 9. Вопросы для защиты

**Чем virtual отличается от =0?** virtual включает возможность переопределения; =0 дополнительно делает метод чисто виртуальным и класс абстрактным, пока он не реализован конкретным подтипом.

**Нужен ли деструктор Rectangle, если его не объявили?** Он существует неявно и остаётся виртуальным благодаря базе; писать пустое тело ради самого наличия не требуется.

**Зачем explicit у Circle?** Предотвращает неожиданное неявное преобразование double в фигуру, например при передаче аргумента функции.

**Почему у Shape::describe вызываются наследники, хотя код написан в базе?** Внутренние вызовы виртуальных name/area/perimeter учитывают динамический тип this.

**Почему fixed(2) не делает площадь внутри строки двухзначной?** Настройка действует на форматирование чисел потоком, а строка уже сформирована раньше.

**Какая длина у (1,2,2)?** 3; число √5 относится к проекции XY.

**Зачем три неравенства треугольника?** Каждая сторона должна быть меньше суммы других; при равенстве треугольник вырожден.

**Почему площадь (3,4,5) равна 6?** По Герону p=6, произведение 6·3·2·1=36, корень 6; также это половина произведения катетов.

**Почему нельзя delete указатель из массива shapes?** Его элементы ссылаются на локальные объекты, созданные без new; массив не владеет ими.

<a id="section-10"></a>

## 10. Сборка

```bash
g++ -std=c++17 -Wall -Wextra -pedantic main.cpp vector2d.cpp vector3d.cpp shape.cpp circle.cpp rectangle.cpp triangle.cpp -o practice_demo
./practice_demo
```

Для ручной проверки ожидать длины 5 и 3, площади 25π, 24 и 6, периметры 10π, 20 и 12. Текст может иметь разное число знаков после точки по объяснённой выше причине.

Справка: [cppreference: виртуальные функции и деструкторы](https://en.cppreference.com/w/cpp/language/virtual.html).
