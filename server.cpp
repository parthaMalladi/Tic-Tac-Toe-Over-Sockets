#pragma once
#include <cstdio>
#include <iostream>
#include <memory>
#include <sys/types.h>   // socket, bind
#include <sys/socket.h>  // socket, bind, listen, inet_ntoa
#include <netinet/in.h>  // htonl, htons, inet_ntoa
#include <arpa/inet.h>   // inet_ntoa
#include <netdb.h>       // gethostbyname
#include <unistd.h>      // read, write, close
#include <strings.h>     // bzero
#include <netinet/tcp.h> // SO_REUSEADDR
#include <sys/uio.h>     // writev
#include <sys/time.h>    // gettimeofday
#include <pthread.h>     // pthread
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <sstream>
#include <fstream>
#include <fcntl.h>
#include <map>
#include <signal.h>

#include "client.h"
#include "server.h"

volatile sig_atomic_t signal_received = 0; // to hold the signal number when a signal is caught

/// @brief Signal handler function
/// @param sig
void handle_signal(int sig)
{
    signal_received = sig;
    std::cout << "Caught signal Ctrl + C: " << sig << std::endl;
}

// sets up the server
void Server::Init(int port)
{
    // setting up the signal handler using sigaction
    struct sigaction sa; // declaring a sigaction struct
    sa.sa_handler = handle_signal;
    sigemptyset(&sa.sa_mask); // ensuring no additional signals are blocked
    sa.sa_flags = 0;
    sigaction(SIGINT, &sa, NULL); // installing the signal handler for SIGINT (Ctrl + C)

    // set up socket
    struct sockaddr_in acceptSock;
    memset(&acceptSock, 0, sizeof(acceptSock));

    acceptSock.sin_family = AF_INET; // IPv4
    acceptSock.sin_port = htons(port);

    // create socket
    this->sd = socket(AF_INET, SOCK_STREAM, 0);
    if (this->sd < 0)
        throw new ErrorHandle("Error creating server socket");

    // reuse
    const int yes = 1;
    setsockopt(this->sd, SOL_SOCKET, SO_REUSEADDR, (char *)&yes, sizeof(yes));

    // Bind
    int error = bind(this->sd, (sockaddr *)&acceptSock, sizeof(acceptSock));
    if (error < 0)
    {
        std::cerr << "Error: Unable to bind" << std::endl;
    }

    // listen (5 clients)
    error = listen(this->sd, 5);
    if (error < 0)
        throw new ErrorHandle("Error: Unablle to listen", error);
   

    std::cout << "Server is Running\n";

    // Accept loop
    while (!signal_received)
    {
        sockaddr_in client;
        socklen_t clientSize = sizeof(client);

        // accept
        int clientSd = accept(this->sd, (sockaddr *)&client, &clientSize);
        std::cout << "Connection accepted: Sd=" << clientSd << std::endl;

        // Create thread to process requests
        clientInfo *info = new clientInfo(this, clientSd);
        int error = pthread_create(&info->threadId, NULL, &Server::threadProc, info);
        pthread_detach(info->threadId);
    }
}

// User register
void Server::registerUser(std::shared_ptr<clientInfo> info)
{
    // Get username
    std::string name = info->client.readString();

    // Assign an ID
    std::shared_ptr<User> user = std::make_shared<User>();
    user->id = this->nextUserId++;
    user->name = name;

    // Add to the database (map)
    this->users.insert({user->id, user});
    std::cout << "New User " << user->id << ", username = " << name << std::endl;

    // save info and send userID to the user.
    info->userId = user->id;
    info->client.sendInt(user->id);
}

// start a new game
void Server::newGame(std::shared_ptr<clientInfo> info)
{
    std::shared_ptr<User> user = this->users.at(info->userId);
    std::shared_ptr<Game> game = std::make_shared<Game>(this->nextGameId++, user->id, user->name);
    // Add new game to map
    this->waiting.insert({game->gameId, game});
    std::cout << "Created Game " << game->gameId << " for user " << user->id << std::endl;
    // send game to client
    info->client.sendGame(game);
}

// get the current  existing game
void Server::getwaiting(std::shared_ptr<clientInfo> info)
{
    // amount of waiting game
    info->client.sendInt(this->waiting.size());
    for (auto game : this->waiting)
    {
        // send ame
        info->client.sendGame(game.second);
    }
}

// Join
void Server::joinGame(std::shared_ptr<clientInfo> info)
{
    int id = info->client.readInt();

    // Get joning userID
    std::shared_ptr<User> user = this->users.at(info->userId);

    // Remove the game from existing game list.
    std::shared_ptr<Game> game = this->waiting.at(id);
    this->waiting.erase(id);

    // Updating info
    game->user2 = user->id;
    game->userName2 = user->name;
    this->activeGames.insert({id, game}); // add to active games data

    // send game
    info->client.sendGame(game);
}

// Check if game started
void Server::isGameStarted(std::shared_ptr<clientInfo> info)
{
    int gameId = info->client.readInt();
    int result = (this->activeGames.find(gameId) != this->activeGames.end());
    info->client.sendInt(result);
}

// Check turn
void Server::isMyTurn(std::shared_ptr<clientInfo> info)
{
    // get the game ID
    int gameId = info->client.readInt();
    // check if the game in the active list
    auto game = this->activeGames.find(gameId);
    // check turn
    int result = game->second->turnOfUser == info->userId;
    // check outcome
    int outcome = checkOutcome(game->second);

    // check winner
    if (outcome == GameResult::User1Win || outcome == GameResult::User2Win)
    {
        outcome = info->userId == game->second->winnerId ? GameResult::Win : GameResult::Lose;
    }

    // send outcome
    info->client.sendInt(outcome);
    // send result
    info->client.sendInt(result);
    // send game again
    info->client.sendGame(game->second);
}

// helper (to check game win or lose)
bool Server::isWin(std::shared_ptr<Game> game, int userId)
{
    // Check vertically.
    for (int i = 0; i < 3; i++)
    {
        if (game->board[0][i] == userId && game->board[1][i] == userId && game->board[2][i] == userId)
        {
            return true;
        }
    }

    // Check horizonally
    for (int i = 0; i < 3; i++)
    {
        if (game->board[i][0] == userId && game->board[i][1] == userId && game->board[i][2] == userId)
        {
            return true;
        }
    }

    // check diagonally
    if (game->board[0][0] == userId && game->board[1][1] == userId && game->board[2][2] == userId)
    {
        return true;
    }
    if (game->board[0][2] == userId && game->board[1][1] == userId && game->board[2][0] == userId)
    {
        return true;
    }

    return false;
}

// check outcome
GameResult Server::checkOutcome(std::shared_ptr<Game> game)
{
    // player 1 won
    if (isWin(game, game->user1))
    {
        game->winnerId = game->user1;
        return GameResult::User1Win;
    }
    // player 2 won
    else if (isWin(game, game->user2))
    {
        game->winnerId = game->user2;
        return GameResult::User2Win;
    }

    // Tie
    int emptyBoxes = 0;
    for (int i = 0; i < 3; i++)
    {
        for (int j = 0; j < 3; j++)
        {
            if (game->board[i][j] == 0)
            {
                emptyBoxes += 1;
            }
        }
    }

    return emptyBoxes == 0 ? GameResult::Tie : GameResult::Continue;
}

// Check turn
void Server::playerTurn(std::shared_ptr<clientInfo> info)
{
    int id = info->client.readInt();
    auto game = this->activeGames.at(id);

    int pos = info->client.readInt() - 1;
    int x = pos / 3;
    int y = pos % 3;
    std::cout << "Player " << info->userId << "'s Turn " << "--> Move: " << pos << std::endl;

    if (x < 0 || x > 2 || y < 0 || y > 2)
    {
        info->client.sendInt(GameResult::InvalidMove);
        info->client.sendGame(game);
        return;
    }

    if (game->board[x][y] != 0 || game->turnOfUser != info->userId)
    {
        info->client.sendInt(GameResult::InvalidMove);
        info->client.sendGame(game);
        return;
    }

    game->board[x][y] = info->userId;

    // Check if the game has concluded.
    auto outcome = checkOutcome(game);

    // Change the player.
    if (game->user1 == info->userId)
    {
        game->turnOfUser = game->user2;
    }
    else
    {
        game->turnOfUser = game->user1;
    }

    if (outcome == GameResult::User1Win || outcome == GameResult::User2Win)
    {
        outcome = info->userId == game->winnerId ? GameResult::Win : GameResult::Lose;
    }

    info->client.sendInt(outcome);
    info->client.sendGame(game);
    return;
}

// used to see what the client would like to do
int Server::pClient(std::shared_ptr<clientInfo> info)
{
    std::cout << "New Client requesting service: threadID = " << info->client.getSd() << std::endl;

    try
    {
        while (true)
        {
            int command = info->client.readInt();
            switch (command)
            {
            case CMD::RegisterUser:
                registerUser(info);
                break;

            case CMD::newGame:
                newGame(info);
                break;

            case CMD::Getwaiting:
                getwaiting(info);
                break;

            case CMD::JoinExistingGame:
                joinGame(info);
                break;

            case CMD::IsGameStarted:
                isGameStarted(info);
                break;

            case CMD::IsMyTurn:
                isMyTurn(info);
                break;

            case CMD::PlayerTurn:
                playerTurn(info);
                break;

            default:
                std::cout << "Invalid command: " << command << std::endl;
                break;
            }
        }
    }
    catch (...)
    {
        std::cout << "Client " << info->client.getSd() << " disconnected" << std::endl;
        close(info->client.getSd()); // closing the client socket
    }
}

// server multithreading
void *Server::threadProc(void *arg)
{
    std::shared_ptr<clientInfo> info((clientInfo *)arg);
    info->server->pClient(info);
    return NULL;
}
