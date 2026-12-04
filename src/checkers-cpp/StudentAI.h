#ifndef STUDENTAI_H
#define STUDENTAI_H
#include "AI.h"
#include "Board.h"
#include <memory>
#include <random>
#include <vector>
#include <mutex>
#include <unordered_map>
#include <utility>
#include <string>
#pragma once

//The following part should be completed by students.
//Students can modify anything except the class name and exisiting functions and varibles.
constexpr double DRAW_REWARD{0.5};
constexpr double KING_MULTIPLIER{3};
constexpr double WIN_REWARD{1.0};
constexpr double LOSS_REWARD{0.0};
constexpr int BLACK_PLAYER{1};
constexpr int WHITE_PLAYER{2};
constexpr int DRAW{-1};
constexpr double EXPLORATION_RATE{1.4};
constexpr int SIMULATIONS{1500};
constexpr int EVALUATIONS{1};
constexpr bool CACHE_ON{1};

class StudentAI : public AI {
  public:
    Board board;
    StudentAI(int col, int row, int p);
    virtual Move GetMove(Move board);
};

class MCTree {
    class MCTSNode {
        Board board;
        Move move;

        // Children don't own their parent, but own their own children
        MCTSNode* parent;
        vector<unique_ptr<MCTSNode>> children;

        vector<Move> unexpandedMoves;
        int result; // 0: ongoing, -1: draw, 1/2: winning player.

        int movingPlayer;

      public:
        mutable mutex ws_lock;
        double w_i;
        unsigned int s_i;

        MCTSNode(const Board& position, const Move& incomingMove,
                 int playerToMove, MCTSNode* parentNode = nullptr);

        // Remove copy & move to prevent dangling pointers
        MCTSNode(const MCTSNode&) = delete;
        MCTSNode& operator=(const MCTSNode&) = delete;
        MCTSNode(MCTSNode&&) = delete;
        MCTSNode& operator=(MCTSNode&&) = delete;

        MCTSNode* expandOne();

        bool isTerminal() const;
        bool isFullyExpanded() const;
        int getResult() const;
        int getMovingPlayer() const;
        double averageReward() const;
        void recordReward(double reward);

        const Board& getBoard() const;
        const Move& getMove() const;
        MCTSNode* getParent() const;
        const vector<unique_ptr<MCTSNode>>& getChildren() const;
        size_t unexpandedMoveCount() const;
        const Move& getNextUnexpandedMove() const;
    };

    double explorationRate;
    MCTSNode root;
    int player;
    std::mt19937 rng{std::random_device{}()};
    MCTSNode& selectChild(MCTSNode& node, int s);
    int rollout(const MCTSNode& node);
    static int oppositePlayer(int player);
    void backpropagate(MCTSNode& node, int result);
    
    static string perfectBoardHash(Board& board); //Very much a class function but 
                                        // I don't want to deal with subclasses
                                        // to add one function.
    static unordered_map<string, vector<vector<Move>>> moveCache;

    static int b; //Basic read write lock since were in c++ 11
    static mutex r;
    static mutex g;

    static void read_lock();
    static void read_unlock();
    static void write_lock();
    static void write_unlock();

  public:
    MCTree(const Board& position, int aiPlayer, double explorationRate);
    Move search(int simulations);
    static vector<vector<Move>> cachedGetAllPossibleMoves(Board& board, int player);
};



#endif //STUDENTAI_H

#ifndef THREAD_POOl2
#define THREAD_POOL2

#include <condition_variable>
#include <functional>
#include <iostream>
#include <mutex>
#include <queue>
#include <thread>

//Stolen off of geeks for geeks lol

class ThreadPool2{
    public:
        ThreadPool2(int num_threads=std::thread::hardware_concurrency());
        ~ThreadPool2();
        void enqueue(std::function<void()>);
        bool empty();

    private:
        std::vector<std::thread> threads;
        std::queue<std::function<void()>> tasks;
        std::mutex queue_mutex;
        bool stop;
};

#endif
