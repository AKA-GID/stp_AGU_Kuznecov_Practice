#include "book.h"

#include <ctime>
#include <exception>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>

namespace {
int failures = 0;

void check(bool condition, const std::string& name) {
    std::cout << (condition ? "[PASS] " : "[FAIL] ") << name << '\n';
    if (!condition) ++failures;
}

template <typename Function>
bool throwsInvalidArgument(Function action, const std::string& message_part) {
    try {
        action();
    } catch (const std::invalid_argument& error) {
        return std::string(error.what()).find(message_part) != std::string::npos;
    }
    return false;
}

void testBook() {
    Book book("1984", "George Orwell", 1949);
    const Book& view = book;
    check(view.title() == "1984" && view.author() == "George Orwell" &&
          view.year() == 1949, "constructor and const getters");
    check(view.isAvailable(), "new book is available through const getter");
    check(view.getInfo() ==
          "Title: 1984, Author: George Orwell, Year: 1949, Status: Available",
          "const getInfo matches the exact available format");

    book.returnBook();
    check(book.isAvailable(), "returning an available book keeps it available");
    book.checkout();
    check(!book.isAvailable(), "checkout makes the book unavailable");
    check(view.getInfo() ==
          "Title: 1984, Author: George Orwell, Year: 1949, Status: Checked Out",
          "getInfo matches the exact checked-out format");
    book.checkout();
    check(!book.isAvailable(), "repeated checkout keeps the book unavailable");
    book.returnBook();
    check(book.isAvailable(), "returnBook restores availability");
    book.returnBook();
    check(book.isAvailable(), "repeated returnBook keeps the book available");
    check(book.title() == "1984" && book.author() == "George Orwell" &&
          book.year() == 1949, "availability changes preserve book details");

    const Book russian("Война и мир", "Л. Толстой", 1869);
    check(russian.getInfo() ==
          "Title: Война и мир, Author: Л. Толстой, Year: 1869, Status: Available",
          "UTF-8 title and author are preserved");
    check(russian.isAvailable(), "book instances have independent availability");

    check(throwsInvalidArgument([] { Book bad("", "Author", 2000); }, "Title"),
          "empty title is rejected with an explanatory message");
    check(throwsInvalidArgument([] { Book bad("Title", "", 2000); }, "Author"),
          "empty author is rejected with an explanatory message");
    check(throwsInvalidArgument([] { Book bad("", "", 2000); }, "Title"),
          "both empty strings are rejected");

    const std::time_t now = std::time(nullptr);
    const std::tm* calendar = std::localtime(&now);
    if (calendar == nullptr) throw std::runtime_error("Cannot determine test year");
    const int current_year = calendar->tm_year + 1900;
    const Book oldest("Title", "Author", 1450);
    const Book newest("Title", "Author", current_year);
    check(oldest.year() == 1450, "lower year boundary is accepted");
    check(newest.year() == current_year, "current year is accepted");
    for (int year : {std::numeric_limits<int>::min(), -1, 0, 1449,
                     current_year + 1, 3000, std::numeric_limits<int>::max()}) {
        check(throwsInvalidArgument([year] { Book bad("Title", "Author", year); },
                                    "Year"),
              "invalid year is rejected: " + std::to_string(year));
    }
    const Book after_error("Valid", "Author", 2000);
    check(after_error.isAvailable(), "valid construction still works after exceptions");
}
}

int main() {
    try {
        testBook();
    } catch (const std::exception& error) {
        check(false, std::string("unexpected exception: ") + error.what());
    }
    if (failures == 0) std::cout << "All tests passed.\n";
    else std::cout << failures << " test(s) failed.\n";
    return failures == 0 ? 0 : 1;
}
