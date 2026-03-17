#pragma once

class Buffer
{

public:
    size_t size;     // size of buffer
    uint8_t *buffer; // buffer

    // constructor
    Buffer(int size)
    {
        this->buffer = new uint8_t[size];
        if (this->buffer == NULL)
        {
            throw new std::exception();
        }

        this->size = size;
    }

    // destructor
    ~Buffer()
    {
        // deletes the buffer
        delete this->buffer;
    }
};
