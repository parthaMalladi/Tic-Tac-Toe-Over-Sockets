#pragma once
#include <cstdio>
#include <vector>
#include <iostream>
#include <memory>
#include <sys/types.h>   //socket, bind
#include <sys/socket.h>  //coket, bind, listen, inet_ntoa
#include <netinet/in.h>  //hton1, htons, inet_ntoa
#include <arpa/inet.h>   //intet_ntoa
#include <netdb.h>       //gethostbyname
#include <unistd.h>      //read, write, close
#include <strings.h>     //bzero
#include <netinet/tcp.h> //SO_REUSEADDR
#include <sys/uio.h>     //writev
#include <pthread.h>     //pthread
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <sstream>
#include <fstream>
#include <fcntl.h>
#include <stdint.h>

#include "socket.h"
#include "errorHandle.h"

using namespace std;

// receving data from buffer
void Socket::receive(void *buffer, int size)
{
    int bytesRead = 0;
    while (bytesRead < size)
    {
        unsigned char *offsetInBuffer = (unsigned char *)buffer + bytesRead;
        int count = recv(this->sd, offsetInBuffer, size - bytesRead, 0);
        if (count <= 0)
        {
            throw new ErrorHandle("Error reciving data", count);
        }

        bytesRead += count;
    }
}

// read int (command)
int Socket::readInt()
{
    int value;
    receive(&value, sizeof(value));
    return value;
}

// read string
string Socket::readString()
{
    int length = 0;
    receive(&length, sizeof(length));

    Buffer buffer(length);
    receive(buffer.buffer, length);

    return std::string((const char *)buffer.buffer, length);
}

// Read Game struct
shared_ptr<Game> Socket::readGame()
{
    std::shared_ptr<Game> game = std::make_shared<Game>();

    game->gameId = readInt();
    game->user1 = readInt();
    game->userName1 = readString();

    game->user2 = readInt();
    game->userName2 = readString();

    game->turnOfUser = readInt();

    for (int i = 0; i < 3; i++)
    {
        for (int j = 0; j < 3; j++)
        {
            game->board[i][j] = readInt();
        }
    }

    return game;
}

// send int (command + move)
void Socket::sendInt(int value)
{
    int err = send(this->sd, &value, sizeof(value), 0);
    if (err < 0)
    {
        throw new ErrorHandle("Error sending data", err);
    }
}

// send string
void Socket::sendString(const std::string &username)
{
    int length = (int)username.length();
    sendInt(length);

    int err = send(this->sd, username.c_str(), length, 0);
    if (err < 0)
    {
        throw new ErrorHandle("Error sending data", err);
    }
}

// send game struct
void Socket::sendGame(std::shared_ptr<Game> game)
{
    sendInt(game->gameId);
    sendInt(game->user1);
    sendString(game->userName1);

    sendInt(game->user2);
    sendString(game->userName2);

    sendInt(game->turnOfUser);

    for (int i = 0; i < 3; i++)
    {
        for (int j = 0; j < 3; j++)
        {
            sendInt(game->board[i][j]);
        }
    }
}
