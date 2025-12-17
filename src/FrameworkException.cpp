#include "FrameworkException.h"

FrameworkException::FrameworkException(const std::string& message, int statusCode)
    : _message(message), _statusCode(statusCode) {
}

const char* FrameworkException::what() const noexcept {
    return _message.c_str();
}

int FrameworkException::statusCode() const {
    return _statusCode;
}
