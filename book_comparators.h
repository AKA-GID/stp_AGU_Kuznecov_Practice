#ifndef BOOK_COMPARATORS_H
#define BOOK_COMPARATORS_H

#include "book.h"

class CompareByPages {
public:
    bool operator()(const Book& a, const Book& b) const {
        return a.pages() < b.pages();
    }
};

class CompareByYear {
public:
    explicit CompareByYear(bool ascending) : ascending_(ascending) {}

    bool operator()(const Book& a, const Book& b) const {
        return ascending_ ? a.year() < b.year() : a.year() > b.year();
    }

private:
    bool ascending_;
};

#endif
