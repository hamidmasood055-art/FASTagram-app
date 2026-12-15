#ifndef FILEEXCEPTION_H
#define FILEEXCEPTION_H

#include "core/AppException.h"

// A data file is missing, too short, or has a wrong header or tag.
class FileException : public AppException {
public:
    explicit FileException(const std::string& text) : AppException(text) {}
};

#endif
