#pragma once
#include <cstdio>
#include <iostream>
#include <sys/types.h>  //socket, bind
#include <sys/socket.h> //coket, bind, listen, inet_ntoa
#include <netinet/in.h> //hton1, htons, inet_ntoa
#include <unistd.h>     //read, write, close
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#include "server.h"
#include "client.h"
#include "socket.h"

int main(int argc, char *argv[])
{
    // if less than 3 arguments recieved then display help
    if (argc < 3)
    {
        std::cerr << "invalid arguments" << std::endl;
        exit(1);
    }

    // Server Call
    if (strcmp(argv[1], "Server") == 0)
    {
        int serverPort = atoi(argv[2]);
        if (serverPort > 0)
        {
            Server server;
            server.Init(serverPort);
            return 0;
        }
    }

    // Client Side Call
    else if (argc >= 4 && strcmp(argv[1], "Client") == 0)
    {
        int serverPort = atoi(argv[3]);
        if (serverPort > 0)
        {
            Client client;
            client.connectToServer(argv[2], serverPort);
            client.run();
        }
    }
}