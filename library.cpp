#include "library.h"
#include "book_comparators.h"

#include <algorithm>
#include <iterator>
#include <ostream>
#include <stdexcept>

void Library::add(const Book& book) {
    books_.push_back(book);
}

void Library::remove(int id) {
    if (id < 0 || static_cast<std::size_t>(id) >= books_.size()) {
        return;
    }
    books_.erase(books_.begin() + id);
}

std::size_t Library::size() const {
    return books_.size();
}

std::ostream& operator<<(std::ostream& os, const Library& library) {
    for (auto it = library.books_.begin(); it != library.books_.end(); ++it) {
        if (it != library.books_.begin()) os << '\n';
        os << it->description();
    }
    return os;
}

void Library::printReverse(std::ostream& os) const {
    for (auto it = books_.rbegin(); it != books_.rend(); ++it) {
        if (it != books_.rbegin()) os << '\n';
        os << it->description();
    }
}

Book Library::first() const {
    if (books_.empty()) {
        throw std::out_of_range("Cannot get the first book of an empty library");
    }
    return *books_.begin();
}

void Library::sortByYear(bool ascending) {
    std::sort(books_.begin(), books_.end(), [ascending](const Book& a, const Book& b) {
        return ascending ? a.year() < b.year() : a.year() > b.year();
    });
}

void Library::sortByPages() {
    std::sort(books_.begin(), books_.end(), CompareByPages{});
}

void Library::sortByTitle() {
    std::sort(books_.begin(), books_.end(), [](const Book& a, const Book& b) {
        return a.title() < b.title();
    });
}

int Library::findByTitle(const std::string& title) const {
    const auto it = std::find_if(books_.begin(), books_.end(),
                               [&title](const Book& book) { return book.title() == title; });
    return it == books_.end() ? -1 : static_cast<int>(std::distance(books_.begin(), it));
}

Library Library::findByAuthor(const std::string& author) const {
    Library result;
    auto it = books_.begin();
    while ((it = std::find_if(it, books_.end(), [&author](const Book& book) {
        return book.author() == author;
    })) != books_.end()) {
        result.add(*it);
        ++it;
    }
    return result;
}

Library Library::findByYearRange(int from, int to) const {
    Library result;
    std::copy_if(books_.begin(), books_.end(), std::back_inserter(result.books_),
                 [from, to](const Book& book) {
                     return book.year() >= from && book.year() <= to;
                 });
    return result;
}

std::size_t Library::countAvailable() const {
    return static_cast<std::size_t>(std::count_if(books_.begin(), books_.end(),
        [](const Book& book) { return book.isAvailable(); }));
}

void Library::removeByAuthor(const std::string& author) {
    const auto it = std::remove_if(books_.begin(), books_.end(),
                                  [&author](const Book& book) { return book.author() == author; });
    books_.erase(it, books_.end());
}

void Library::removeUnavailable() {
    const auto it = std::remove_if(books_.begin(), books_.end(),
                                 [](const Book& book) { return !book.isAvailable(); });
    books_.erase(it, books_.end());
}
