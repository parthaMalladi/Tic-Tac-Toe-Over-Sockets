#pragma once

#include "buffer.h"
#include "game.h"
#include <memory>

class Socket
{

protected:
    int sd;

public:
    // constructor
    Socket(int sd = -1)
    {
        this->sd = sd;
    }
    // desctructor
    ~Socket()
    {
        if (this->sd >= 0)
        {
            close(this->sd); // close socket
            this->sd = -1;   // pointer to null
        }
    }

    // receiving data from buffer
    void receive(void *buffer, int size);

    // read data
    int readInt();
    std::string readString();
    std::shared_ptr<Game> readGame();

    // sending data
    void sendInt(int value);
    void sendString(const std::string &username);
    void sendGame(std::shared_ptr<Game> game);

    // socket descriptor
    int getSd()
    {
        return this->sd;
    }
};
