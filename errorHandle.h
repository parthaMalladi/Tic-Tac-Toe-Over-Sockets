#pragma once
#include <string>

class ErrorHandle
{
    std::string message;
    int err;

public:
    ErrorHandle(const std::string &message, int err = -1)
    {
        this->message = message;
        this->err = err;
    }
};
