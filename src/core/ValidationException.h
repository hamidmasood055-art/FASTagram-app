#ifndef VALIDATIONEXCEPTION_H
#define VALIDATIONEXCEPTION_H

#include "core/AppException.h"

// A value broke a class rule (empty name, bad roll number, short password...).
class ValidationException : public AppException {
public:
    explicit ValidationException(const std::string& text) : AppException(text) {}
};

#endif
