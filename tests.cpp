#include "library.h"
#include "book_comparators.h"

#include <algorithm>
#include <exception>
#include <initializer_list>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
int failures = 0;

void check(bool condition, const std::string& name) {
    std::cout << (condition ? "[PASS] " : "[FAIL] ") << name << '\n';
    if (!condition) ++failures;
}

template <typename Exception, typename Action>
bool throws(Action action) {
    try { action(); } catch (const Exception&) { return true; }
    return false;
}

std::string text(const Library& library) {
    std::ostringstream os;
    os << library;
    return os.str();
}

bool order(const Library& library, std::initializer_list<std::string> titles) {
    if (library.size() != titles.size()) return false;
    int index = 0;
    for (const auto& title : titles) {
        if (library.findByTitle(title) != index++) return false;
    }
    return true;
}

Library sample() {
    Library lib;
    lib.add(Book("Dune", "Frank Herbert", 1965, 412));
    lib.add(Book("1984", "George Orwell", 1949, 328));
    lib.add(Book("War and Peace", "Leo Tolstoy", 1869, 1225));
    lib.add(Book("Animal Farm", "George Orwell", 1945, 112));
    lib.add(Book("The Hobbit", "J.R.R. Tolkien", 1937, 310));
    lib.add(Book("Foundation", "Isaac Asimov", 1951, 255));
    return lib;
}

void testBookAndComparators() {
    Book old("Old", "Author", 1450, 10);
    const Book recent("Recent", "Author", 2025, 20);
    check(old.title() == "Old" && old.author() == "Author" && old.year() == 1450 &&
          old.pages() == 10, "inherited constructor and getters");
    check(recent.description() == "Recent by Author (2025, 20 pages)", "inherited description format");
    check(throws<std::invalid_argument>([] { Book("", "A", 2000, 1); }) &&
          throws<std::invalid_argument>([] { Book("T", "", 2000, 1); }), "empty fields rejected");
    check(throws<std::invalid_argument>([] { Book("T", "A", 1449, 1); }) &&
          throws<std::invalid_argument>([] { Book("T", "A", 2026, 1); }), "inherited year limits preserved");
    check(throws<std::invalid_argument>([] { Book("T", "A", 2000, 0); }) &&
          throws<std::invalid_argument>([] { Book("T", "A", 2000, -1); }), "nonpositive pages rejected");
    check(recent.isAvailable(), "new book is available through const getter");
    old.checkout(); old.checkout();
    check(!old.isAvailable(), "repeated checkout is idempotent");
    old.returnBook(); old.returnBook();
    check(old.isAvailable(), "repeated return is idempotent");
    check(compareByYear(old, recent) && !compareByYear(recent, old) && !compareByYear(old, old),
          "free year comparator is strict");
    const CompareByPages pages;
    const CompareByYear ascending(true), descending(false);
    check(pages(old, recent) && !pages(recent, old) && !pages(old, old), "page functor is strict");
    check(ascending(old, recent) && !ascending(recent, old) && !ascending(old, old),
          "ascending stateful functor is strict");
    check(descending(recent, old) && !descending(old, recent) && !descending(old, old),
          "descending stateful functor is strict");
    std::vector<Book> books = {recent, old};
    std::sort(books.begin(), books.end(), compareByYear);
    check(books.front().title() == "Old", "std::sort accepts the free function");
    std::sort(books.begin(), books.end(), descending);
    check(books.front().title() == "Recent", "std::sort accepts the stateful functor");
}

void testIteratorsAndSorts() {
    Library lib = sample();
    const Library& view = lib;
    const std::string initial = text(view);
    std::ostringstream reverse;
    view.printReverse(reverse);
    check(initial == "Dune by Frank Herbert (1965, 412 pages)\n"
                     "1984 by George Orwell (1949, 328 pages)\n"
                     "War and Peace by Leo Tolstoy (1869, 1225 pages)\n"
                     "Animal Farm by George Orwell (1945, 112 pages)\n"
                     "The Hobbit by J.R.R. Tolkien (1937, 310 pages)\n"
                     "Foundation by Isaac Asimov (1951, 255 pages)", "exact forward iterator output");
    check(reverse.str() == "Foundation by Isaac Asimov (1951, 255 pages)\n"
                           "The Hobbit by J.R.R. Tolkien (1937, 310 pages)\n"
                           "Animal Farm by George Orwell (1945, 112 pages)\n"
                           "War and Peace by Leo Tolstoy (1869, 1225 pages)\n"
                           "1984 by George Orwell (1949, 328 pages)\n"
                           "Dune by Frank Herbert (1965, 412 pages)", "exact reverse iterator output");
    check(text(lib) == initial, "reverse output does not reorder storage");
    Book copy = view.first(); copy.checkout();
    check(copy.title() == "Dune" && view.first().isAvailable(), "first returns an independent copy");
    std::ostringstream chain;
    check(&(chain << view) == &chain, "output operator returns its stream");
    lib.sortByYear();
    check(order(lib, {"War and Peace", "The Hobbit", "Animal Farm", "1984", "Foundation", "Dune"}),
          "default sort orders all years ascending");
    lib.sortByYear(false);
    check(order(lib, {"Dune", "Foundation", "1984", "Animal Farm", "The Hobbit", "War and Peace"}),
          "descending lambda orders all years");
    lib.sortByYear(true);
    check(lib.first().title() == "War and Peace", "explicit ascending restores the oldest first");
    lib.sortByPages();
    check(order(lib, {"Animal Farm", "Foundation", "The Hobbit", "1984", "Dune", "War and Peace"}),
          "page functor sorts all books ascending");
    lib.sortByTitle();
    check(order(lib, {"1984", "Animal Farm", "Dune", "Foundation", "The Hobbit", "War and Peace"}),
          "title lambda sorts lexicographically");
    Library ties;
    ties.add(Book("Same", "A", 2000, 100));
    ties.add(Book("Same", "B", 2000, 100));
    ties.sortByYear(); ties.sortByYear(false); ties.sortByPages(); ties.sortByTitle();
    check(ties.size() == 2 && ties.findByAuthor("A").size() == 1 && ties.findByAuthor("B").size() == 1,
          "equal sorting keys preserve both books without assuming stable order");
}

void testSearchAndRemoval() {
    Library lib = sample();
    const Library& view = lib;
    const std::string initial = text(lib);
    check(view.findByTitle("Dune") == 0 && view.findByTitle("1984") == 1 &&
          view.findByTitle("Foundation") == 5, "title search returns first, middle and last indexes");
    check(view.findByTitle("Missing") == -1 && view.findByTitle("dune") == -1,
          "missing and differently cased titles return minus one");
    Library duplicates = lib;
    duplicates.add(Book("1984", "Other", 2000, 20));
    check(duplicates.findByTitle("1984") == 1, "duplicate title search returns the first match");
    Library authors = view.findByAuthor("George Orwell");
    check(order(authors, {"1984", "Animal Farm"}), "author search finds nonadjacent matches in source order");
    check(view.findByAuthor("Missing").size() == 0, "missing author gives empty library");
    check(order(view.findByYearRange(1900, 1950), {"1984", "Animal Farm", "The Hobbit"}),
          "year filter preserves source order");
    check(order(view.findByYearRange(1945, 1949), {"1984", "Animal Farm"}), "year filter includes both endpoints");
    check(order(view.findByYearRange(1965, 1965), {"Dune"}), "single year range is inclusive");
    check(view.findByYearRange(2000, 1900).size() == 0 && view.findByYearRange(2000, 2010).size() == 0,
          "reversed and unmatched ranges return empty libraries");
    check(view.findByYearRange(1450, 2025).size() == 6 && view.countAvailable() == 6,
          "full range and availability include all original books");
    authors.remove(0);
    check(text(lib) == initial, "filters and modifying their results do not change the source");

    Book unavailable("Loan", "Lender", 2000, 50); unavailable.checkout();
    lib.add(unavailable);
    unavailable.returnBook();
    check(lib.size() == 7 && lib.countAvailable() == 6, "add copies availability independently");
    check(!view.findByAuthor("Lender").first().isAvailable() &&
          !view.findByYearRange(2000, 2000).first().isAvailable(), "both filters preserve checkout status");
    lib.sortByYear(); lib.sortByPages(); lib.sortByTitle();
    check(lib.countAvailable() == 6, "sorts preserve availability");
    lib.removeByAuthor("George Orwell");
    check(order(lib, {"Dune", "Foundation", "Loan", "The Hobbit", "War and Peace"}) &&
          lib.countAvailable() == 4, "erase-remove deletes every author match and preserves survivors");
    lib.removeUnavailable();
    check(order(lib, {"Dune", "Foundation", "The Hobbit", "War and Peace"}) &&
          lib.countAvailable() == 4, "erase-remove deletes unavailable books and preserves survivor order");
    const std::string remaining = text(lib);
    lib.removeByAuthor("Missing"); lib.removeUnavailable();
    lib.remove(-1); lib.remove(100);
    check(text(lib) == remaining, "missing author, no unavailable books and invalid indexes do nothing");
    lib.remove(1);
    check(order(lib, {"Dune", "The Hobbit", "War and Peace"}), "inherited index removal still works");

    Library adjacent;
    adjacent.add(Book("A", "Same", 2000, 1)); adjacent.add(Book("B", "Same", 2000, 1));
    adjacent.removeByAuthor("Same");
    check(adjacent.size() == 0, "author removal handles adjacent matches and removes all books");
    Library loans;
    unavailable.checkout(); loans.add(unavailable); loans.add(unavailable);
    check(loans.countAvailable() == 0, "all checked-out books count as zero available");
    loans.removeUnavailable();
    check(loans.size() == 0, "unavailable removal handles adjacent matches and removes all books");
}

void testEmptyAndSingleton() {
    Library empty;
    const Library& view = empty;
    std::ostringstream reverse;
    view.printReverse(reverse);
    check(view.size() == 0 && text(view).empty() && reverse.str().empty(), "empty outputs contain no stray newline");
    check(throws<std::out_of_range>([&] { view.first(); }), "first rejects an empty library");
    check(view.findByTitle("A") == -1 && view.findByAuthor("A").size() == 0 &&
          view.findByYearRange(1450, 2025).size() == 0 && view.countAvailable() == 0,
          "empty searches and availability are safe");
    empty.sortByYear(); empty.sortByYear(false); empty.sortByPages(); empty.sortByTitle();
    empty.removeByAuthor("A"); empty.removeUnavailable(); empty.remove(0);
    check(empty.size() == 0, "all empty sorts and removals are safe");
    empty.add(Book("Only", "A", 2000, 1));
    empty.sortByYear(); empty.sortByYear(false); empty.sortByPages(); empty.sortByTitle();
    std::ostringstream single_reverse;
    empty.printReverse(single_reverse);
    check(order(empty, {"Only"}) && text(empty) == single_reverse.str(), "singleton sorts and reverse output work");
    empty.remove(0);
    check(empty.size() == 0, "inherited remove can delete the last book");
}
}

int main() {
    try {
        testBookAndComparators();
        testIteratorsAndSorts();
        testSearchAndRemoval();
        testEmptyAndSingleton();
    } catch (const std::exception& error) {
        check(false, std::string("unexpected exception: ") + error.what());
    }
    if (failures == 0) std::cout << "All tests passed.\n";
    else std::cout << failures << " test(s) failed.\n";
    return failures == 0 ? 0 : 1;
}
