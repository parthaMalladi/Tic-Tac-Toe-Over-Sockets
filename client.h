#pragma once

#include <map>

#include "socket.h"

enum CMD
{
    RegisterUser = 100,
    Getwaiting = 1,
    JoinExistingGame = 2,
    newGame = 3,
    IsGameStarted = 4,
    IsMyTurn = 5,
    PlayerTurn = 6
};

enum GameResult
{
    // Move (1 - false, 2- true)
    InvalidMove = 1,
    Continue = 2,
    // user win
    User1Win = 3,
    User2Win = 4,
    // outcome
    Win = 1000,
    Lose = 1001,
    Tie = 5,

};

class Client : public Socket
{
    int userId; // ID associated with each user

public:
    // constructor - intitially sets the userID to 0
    Client()
    {
        userId = 0;
    }

    ~Client();
    // connect to server
    void connectToServer(const char *server, int serverPort);
    void run();

private:
    // username
    void welcome();
    // DB of available game
    void listAvailableGames();
    // game play logic
    void playGame(std::shared_ptr<Game> game);
    // get the sign
    char getXorO(std::shared_ptr<Game> game, int x, int y);
    // display board
    void displayBoard(const std::shared_ptr<Game> &game);

    
    int startNewGame();
    void endGame(int outcome);

    // Shared Pointers
    // store game struct +turn
    std::shared_ptr<Game> waitForTurn(std::shared_ptr<Game> game);
    // stores waiting games
    std::map<int, std::shared_ptr<Game>> getwaiting();
    std::shared_ptr<Game> joinExistingGame(int id);
};