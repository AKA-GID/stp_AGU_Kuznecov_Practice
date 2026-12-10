#ifndef LIBRARY_H
#define LIBRARY_H

#include <cstddef>
#include <iosfwd>
#include <vector>

#include "book.h"

class Library {
public:
    Library() = default;

    void add(const Book& book);
    void remove(int id);
    std::size_t size() const;
    void printReverse(std::ostream& os) const;
    Book first() const;

    void sortByYear(bool ascending = true);
    void sortByPages();
    void sortByTitle();

    int findByTitle(const std::string& title) const;
    Library findByAuthor(const std::string& author) const;
    Library findByYearRange(int from, int to) const;
    std::size_t countAvailable() const;
    void removeByAuthor(const std::string& author);
    void removeUnavailable();

    friend std::ostream& operator<<(std::ostream& os, const Library& library);

private:
    // vector растёт по мере добавления и хранит только существующие книги;
    // массивы фиксированного размера тратят место или ограничивают вместимость.
    std::vector<Book> books_;
};

#endif // LIBRARY_H
