#pragma once
#include <map>
#include <string>
#include <vector>
#include <algorithm>
#include <memory>
#include <unordered_map>
#include <fstream>

#include "socket.h"
#include "errorHandle.h"
#include "client.h"

class Server;

struct clientInfo
{
    Server *server;     // Server
    Socket client;      // Client socket
    int userId;         // USer ID
    pthread_t threadId; // thread

    // constructor sets server, slient socket, threadID to 0, and userID to -1
    clientInfo(Server *server, int sd) : server(server), client(sd), threadId(0), userId(-1)
    {
    }

    
};

// Struct used to store all information about a player
struct User
{
    std::string name; // username
    int id;           // players ID
};

class Server : public Socket
{

    int nextUserId = 1;   // user ID
    int nextGameId = 100; // game ID

    std::map<int, std::shared_ptr<User>> users;       // player info datatase
    std::map<int, std::shared_ptr<Game>> activeGames; // active game datbase
    std::map<int, std::shared_ptr<Game>> waiting;     // current waiting game database
    // std::unordered_map<std::string, int> leaderboard; // Map: player name -> score

public:
    // constructor
    Server() {}

    // destructor
    ~Server() {}

    void Init(int port);

private:
    // Register
    void registerUser(std::shared_ptr<clientInfo> info);
    // start Game
    void newGame(std::shared_ptr<clientInfo> info);
    // Get waiting game
    void getwaiting(std::shared_ptr<clientInfo> info);
    // Join
    void joinGame(std::shared_ptr<clientInfo> info);
    // Check if game is started
    void isGameStarted(std::shared_ptr<clientInfo> info);
    // Isturn
    void isMyTurn(std::shared_ptr<clientInfo> info);
    // get player turn
    void playerTurn(std::shared_ptr<clientInfo> info);
    // process client req
    int pClient(std::shared_ptr<clientInfo> info);
    // winner (true false)
    bool isWin(std::shared_ptr<Game> game, int userId);
    // check outcome for endgame process
    GameResult checkOutcome(std::shared_ptr<Game> game);
    // process thread requested from clients
    static void *threadProc(void *arg);

};