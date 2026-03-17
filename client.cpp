#pragma once
#include <iostream>
#include <cstdio>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <unistd.h>
#include <strings.h>
#include <netinet/tcp.h>
#include <sys/uio.h>
#include <pthread.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <fstream>
#include <sstream>
#include <map>
#include <memory>

#include "client.h"

Client::~Client()
{
    if (sd >= 0)
    {
        close(sd);
        sd = -1;
    }    
}

// Main function to run the client
void Client::run()
{
    welcome(); // Display welcome message and register user

    while (true)
    {
        // Display the main menu
        std::cout << "\n__________________________" << std::endl;
        std::cout << "           MENU            " << std::endl;
        std::cout << "__________________________" << std::endl;
        std::cout << "\n--------------------------" << std::endl;
        std::cout << "| 1.List available games |" << std::endl;
        std::cout << "--------------------------" << std::endl;
        std::cout << "" << std::endl;
        std::cout << "   --------------------" << std::endl;
        std::cout << "   | 2.Start new game |" << std::endl;
        std::cout << "   --------------------\n"
                  << std::endl;
        std::cout << "       ----------" << std::endl;
        std::cout << "       | 3.Quit |" << std::endl;
        std::cout << "       ----------\n"
                  << std::endl;
        std::cout << "Option (1 | 2 | 3): ";

        std::string input;
        std::cin >> input;

        // Handle user choice
        if (input == "1")
            listAvailableGames(); // List games waiting for players
        else if (input == "2")
            startNewGame(); // Start a new game
        else if (input == "3")
            exit(0); // Exit the application
    }
    close(sd);
}

// Establish a connection to the server
void Client::connectToServer(const char *server, int serverPort)
{
    struct hostent *host = gethostbyname(server); // Resolve server hostname
    if (host == NULL)
    {
        std::cerr << "Server Name is invalid" << std::endl;
    }

    sockaddr_in sendSockAddr;
    bzero((char *)&sendSockAddr, sizeof(sendSockAddr));

    sendSockAddr.sin_family = AF_INET;                                                          // Set address family to Internet
    sendSockAddr.sin_addr.s_addr = inet_addr(inet_ntoa(*(struct in_addr *)*host->h_addr_list)); // Server IP
    sendSockAddr.sin_port = htons(serverPort);                                                  // Server port

    this->sd = socket(AF_INET, SOCK_STREAM, 0); // Create socket
    if (this->sd < 0)
    {
        std::cerr << "ERROR: socket is not created" << std::endl;
    }

    int result = ::connect(this->sd, (sockaddr *)&sendSockAddr, sizeof(sendSockAddr)); // Connect to server
    if (result < 0)
    {
        std::cerr << "ERROR: Server is not created" << std::endl;
    }

    std::cout << "Succesfully Connect to Server" << std::endl;
}

// Display a welcome message and register the user
void Client::welcome()
{
    std::cout << "Why are you here? Go home, you have better things to do\n";
    std::cout << "Username: ";
    std::string username;
    std::cin >> username;

    sendInt(CMD::RegisterUser); // Send registration command
    sendString(username);       // Send username

    this->userId = readInt(); // Receive and store user ID
    std::cout << "Id: " << userId << std::endl;
}

// Determine the symbol ('X' or 'O') for a player at a given board position
char Client::getXorO(std::shared_ptr<Game> game, int x, int y)
{
    int id = game->board[x][y];
    if (id == 0)
    {
        return '-'; // Empty cell
    }

    // Determine symbol based on the relationship with this->userId
    return (id == this->userId) ? 'X' : 'O';
}

void Client::displayBoard(const std::shared_ptr<Game> &game)
{
    std::cout << getXorO(game, 0, 0) << " | " << getXorO(game, 0, 1) << " | " << getXorO(game, 0, 2) << std::endl;
    std::cout << "---------" << std::endl;
    std::cout << getXorO(game, 1, 0) << " | " << getXorO(game, 1, 1) << " | " << getXorO(game, 1, 2) << std::endl;
    std::cout << "---------" << std::endl;
    std::cout << getXorO(game, 2, 0) << " | " << getXorO(game, 2, 1) << " | " << getXorO(game, 2, 2) << std::endl;
}

// Main gameplay loop
void Client::playGame(std::shared_ptr<Game> game)
{
    std::cout << "----------------------------------" << std::endl;
    std::cout << "__________MATCH STARTING__________" << std::endl;
    std::cout << "----------------------------------" << std::endl;

    while (true)
    {
        game = waitForTurn(game); // Wait for the player's turn

        // Display the current board state
        system("clear");
        displayBoard(game);

        // Prompt for and send the player's move
        std::cout << "You are 'X'. Enter your Move (1-9): " << std::endl;
        std::string input;
        std::cin >> input;

        int pos = atoi(input.c_str());
        sendInt(CMD::PlayerTurn);
        sendInt(game->gameId);
        sendInt(pos);

        int outcome = readInt(); // Receive game outcome
        game = readGame();       // Update the game state
        displayBoard(game);
        endGame(outcome); // Handle the end of the game
    }
}

// Handle the end of a game and display results
void Client::endGame(int outcome)
{
    std::string input;

    // Evaluate the game outcome
    switch (outcome)
    {
    case GameResult::Win:
        std::cout << "You Won! But why are you still here?" << std::endl;
        std::cout << "Enter 0 to quit:  " << std::endl;
        std::cin >> input;

        if (input == "0")
            exit(0);
        break;
    case GameResult::Lose:
        std::cout << "You Lost!" << std::endl;
        std::cout << "Enter 0 to quit:   " << std::endl;
        std::cin >> input;

        if (input == "0")
            exit(0);
        break;
    case GameResult::Tie:
        std::cout << "Tie!" << std::endl;
        std::cout << "Enter 0 to quit:  " << std::endl;
        std::cin >> input;

        if (input == "0")
            exit(0);
        break;
    }
}

// Wait for the opponent's turn to finish
std::shared_ptr<Game> Client::waitForTurn(std::shared_ptr<Game> game)
{
    std::cout << "Opponent's Turn: ";

    while (true)
    {
        sendInt(CMD::IsMyTurn); // Check if it's the player's turn
        sendInt(game->gameId);

        int outcome = readInt(); // Read game status
        int result = readInt();  // Determine if the opponent's turn is over
        game = readGame();       // Update game state
        endGame(outcome);        // Handle end of game if applicable

        if (result > 0)
        {
            std::cout << std::endl;
            break;
        }

        sleep(1); // Wait before polling again
    }

    return game;
}

// List available games waiting for players
void Client::listAvailableGames()
{
    auto games = getwaiting(); // Get list of waiting games
    if (games.size() == 0)
    {
        system("clear");
        std::cout << "--> There are no available games. Please start a new game.<--" << std::endl;
        return;
    }

    std::cout << "***********************" << std::endl;
    std::cout << "*List of waiting games*" << std::endl;
    std::cout << "***********************" << std::endl;

    for (auto game : games)
    {
        std::cout << "Game " << game.second->gameId << ", Joined By: " << game.second->userName1 << std::endl;
    }

    std::cout << std::endl;
    std::cout << "Choose a Game Id or enter to return to main menu: ";

    std::string input;
    std::cin >> input;

    int selectedId = atoi(input.c_str());
    if (games.find(selectedId) == games.end())
    {
        std::cout << "Invalid Game ID" << std::endl;
        return;
    }
    auto joinedGame = joinExistingGame(selectedId); // Join selected game
    playGame(joinedGame);                           // Start playing
}

// Retrieve a list of games waiting for players
std::map<int, std::shared_ptr<Game>> Client::getwaiting()
{
    sendInt(CMD::Getwaiting);

    int total = readInt(); // Total number of waiting games
    std::map<int, std::shared_ptr<Game>> games;
    for (int i = 0; i < total; i++)
    {
        auto game = readGame();
        games.insert({game->gameId, game});
    }

    return games;
}

// Join an existing game by ID
std::shared_ptr<Game> Client::joinExistingGame(int id)
{
    sendInt(CMD::JoinExistingGame);
    sendInt(id);
    return readGame();
}

// Start a new game
int Client::startNewGame()
{
    sendInt(CMD::newGame); // Send command to start a new game
    auto game = readGame();
    std::cout << "New Game Started: " << game->gameId << ", waiting for second player: ";
    std::cout.flush();

    while (true)
    {
        sendInt(CMD::IsGameStarted); // Check if the game has started
        sendInt(game->gameId);
        int result = readInt();
        if (result > 0)
        {
            std::cout << std::endl;
            break;
        }
        sleep(1); // Wait before polling again
    }

    playGame(game); // Begin gameplay
}
