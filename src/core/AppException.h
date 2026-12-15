#ifndef APPEXCEPTION_H
#define APPEXCEPTION_H

#include <exception>
#include <string>

// Base of every error this program throws. Application catches it in one place (D3).
class AppException : public std::exception {
private:
    std::string message;

public:
    explicit AppException(const std::string& text) : message(text) {}
    virtual ~AppException() {}

    const char* what() const noexcept override { return message.c_str(); }
};

#endif
