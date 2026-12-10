#include "book.h"

#include <ctime>
#include <stdexcept>

Book::Book(std::string title, std::string author, int year)
    : title_(title), author_(author), year_(year) {
    if (!isValidData(title_, author_, year_)) {
        if (title_.empty()) {
            throw std::invalid_argument("Title must not be empty");
        }
        if (author_.empty()) {
            throw std::invalid_argument("Author must not be empty");
        }
        throw std::invalid_argument("Year must be between 1450 and the current year");
    }
}

bool Book::isValidData(std::string title, std::string author, int year) {
    if (title.empty() || author.empty() || year < 1450) {
        return false;
    }
    const std::time_t now = std::time(nullptr);
    const std::tm* calendar = std::localtime(&now);
    if (calendar == nullptr) {
        throw std::runtime_error("Cannot determine the current year");
    }
    const int current_year = calendar->tm_year + 1900;
    return year <= current_year;
}

const std::string& Book::title() const {
    return title_;
}

const std::string& Book::author() const {
    return author_;
}

int Book::year() const {
    return year_;
}

bool Book::isAvailable() const {
    return is_available_;
}

void Book::checkout() {
    is_available_ = false;
}

void Book::returnBook() {
    is_available_ = true;
}

std::string Book::getInfo() const {
    return "Title: " + title_ + ", Author: " + author_ +
           ", Year: " + std::to_string(year_) + ", Status: " +
           (is_available_ ? "Available" : "Checked Out");
}
