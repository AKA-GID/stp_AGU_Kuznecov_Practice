#include "library.h"
#include "book_comparators.h"

#include <algorithm>
#include <exception>
#include <iostream>
#include <stdexcept>
#include <vector>

int main() {
    try {
        Library lib;
        lib.add(Book("Dune", "Frank Herbert", 1965, 412));
        lib.add(Book("1984", "George Orwell", 1949, 328));
        lib.add(Book("War and Peace", "Leo Tolstoy", 1869, 1225));
        lib.add(Book("Animal Farm", "George Orwell", 1945, 112));
        lib.add(Book("The Hobbit", "J.R.R. Tolkien", 1937, 310));
        lib.add(Book("Foundation", "Isaac Asimov", 1951, 255));

        std::cout << "Forward order:\n" << lib << "\n\nReverse order:\n";
        lib.printReverse(std::cout);
        std::cout << "\n\nFirst book: " << lib.first().description() << '\n';
        try {
            const Library empty;
            (void)empty.first();
        } catch (const std::out_of_range& error) {
            std::cout << "Empty library: " << error.what() << '\n';
        }

        std::vector<Book> example = {Book("Dune", "Frank Herbert", 1965, 412),
                                     Book("1984", "George Orwell", 1949, 328)};
        std::sort(example.begin(), example.end(), compareByYear);
        std::cout << "\nFree function (oldest first):\n";
        for (const Book& book : example) std::cout << book.description() << '\n';
        for (bool ascending : {true, false}) {
            std::sort(example.begin(), example.end(), CompareByYear(ascending));
            std::cout << "Stateful functor, ascending=" << std::boolalpha << ascending << ":\n";
            for (const Book& book : example) std::cout << book.description() << '\n';
        }

        lib.sortByYear();
        std::cout << "\nBy year (default ascending):\n" << lib << '\n';
        lib.sortByPages();
        std::cout << "\nBy pages (functor):\n" << lib << '\n';
        lib.sortByTitle();
        std::cout << "\nBy title (lambda):\n" << lib << '\n';
        lib.sortByYear(true);
        std::cout << "\nBy year ascending (capturing lambda):\n" << lib << '\n';
        lib.sortByYear(false);
        std::cout << "\nBy year descending (capturing lambda):\n" << lib << '\n';

        std::cout << "\nIndex of 1984: " << lib.findByTitle("1984")
                  << "\nIndex of Missing: " << lib.findByTitle("Missing")
                  << "\n\nGeorge Orwell:\n" << lib.findByAuthor("George Orwell")
                  << "\n\nYears 1900-1950 inclusive:\n" << lib.findByYearRange(1900, 1950) << '\n';
        Book checked_out("Brave New World", "Aldous Huxley", 1932, 311);
        checked_out.checkout();
        lib.add(checked_out);
        std::cout << "\nBefore removal:\n" << lib
                  << "\nTotal: " << lib.size() << ", available: " << lib.countAvailable() << '\n';
        lib.removeByAuthor("George Orwell");
        std::cout << "\nAfter removing George Orwell:\n" << lib << "\nSize: " << lib.size() << '\n';
        lib.removeUnavailable();
        std::cout << "\nAfter removing unavailable books:\n" << lib << "\nSize: " << lib.size() << '\n';
        lib.removeByAuthor("Missing author");
        std::cout << "\nAfter removing a missing author:\n" << lib << "\nSize: " << lib.size() << '\n';
    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << '\n';
        return 1;
    }
    return 0;
}
