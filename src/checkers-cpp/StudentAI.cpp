#include "StudentAI.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <utility>
#include <mutex>
#include <iostream>
#include <utility>

//The following part should be completed by students.
//The students can modify anything except the class name and exisiting functions and varibles.
StudentAI::StudentAI(int col, int row, int p) : AI(col, row, p) {
    board = Board(col, row, p);
    board.initializeGame();
    player = 2;
}

Move StudentAI::GetMove(Move move) {
    if (move.seq.empty()) {
        player = 1;
    } else {
        board.makeMove(move, player == 1 ? 2 : 1);
    }

    MCTree tree(board, player, EXPLORATION_RATE);
    Move aiMove{tree.search(SIMULATIONS)};
    board.makeMove(aiMove, player);
    return aiMove;
}

int MCTree::oppositePlayer(int player) {
    if (!(player == 1 || player == 2))
        throw invalid_argument("Player must be B (1) or W (2)");
    return 3 - player;
}

MCTree::MCTSNode::MCTSNode(const Board& position, const Move& incomingMove,
        int playerToMove, MCTSNode* parentNode)
    : board(position), move(incomingMove), parent(parentNode), children(),
    unexpandedMoves(), result(0), movingPlayer(playerToMove), w_i(0.0),
    s_i(0) {
        if (movingPlayer != 1 && movingPlayer != 2) {
            throw invalid_argument("MCTSNode player must be 1 or 2");
        }

        // Catch ties and return sentinel
        if (board.tieCount >= board.tieMax) {
            result = DRAW;
            return;
        }

        const auto movesByChecker = MCTree::cachedGetAllPossibleMoves(board, movingPlayer);
        for (const auto& checkerMoves : movesByChecker) {
            unexpandedMoves.insert(unexpandedMoves.end(), checkerMoves.begin(),
                    checkerMoves.end());
        }
        if (unexpandedMoves.empty()) {
            result = oppositePlayer(movingPlayer);
        }
    }

MCTree::MCTSNode* MCTree::MCTSNode::expandOne() {
    if (isTerminal() || isFullyExpanded()) {
        return nullptr;
    }

    const Move nextMove = getNextUnexpandedMove();

    Board nextBoard = board;
    nextBoard.makeMove(nextMove, movingPlayer);

    unique_ptr<MCTSNode> child(
            new MCTSNode(nextBoard, nextMove, oppositePlayer(movingPlayer), this));
    children.push_back(std::move(child));
    unexpandedMoves.pop_back();
    return children.back().get();
}

bool MCTree::MCTSNode::isTerminal() const { return result != 0; }

bool MCTree::MCTSNode::isFullyExpanded() const {
    return unexpandedMoves.empty();
}

int MCTree::MCTSNode::getResult() const { return result; }

int MCTree::MCTSNode::getMovingPlayer() const { return movingPlayer; }

double MCTree::MCTSNode::averageReward() const {
    std::lock_guard<std::mutex> guard(ws_lock);
    return s_i == 0 ? 0.0 : w_i / s_i;
}

void MCTree::MCTSNode::recordReward(double reward) {
    if (!isfinite(reward) || reward < 0.0 || reward > 1.0) {
        throw invalid_argument("MCTS reward must be between 0 and 1");
    }
    std::lock_guard<std::mutex> guard(ws_lock);
    w_i += reward;
    ++s_i;
}

const Board& MCTree::MCTSNode::getBoard() const { return board; }

const Move& MCTree::MCTSNode::getMove() const { return move; }

MCTree::MCTSNode* MCTree::MCTSNode::getParent() const { return parent; }

const vector<unique_ptr<MCTree::MCTSNode>>&
MCTree::MCTSNode::getChildren() const {
    return children;
}

size_t MCTree::MCTSNode::unexpandedMoveCount() const {
    return unexpandedMoves.size();
}

const Move& MCTree::MCTSNode::getNextUnexpandedMove() const {
    return unexpandedMoves.back();
}

MCTree::MCTree(const Board& position, int aiPlayer, double explorationRate)
    : explorationRate(explorationRate), root(position, Move(), aiPlayer),
    player(aiPlayer) {}

    MCTree::MCTSNode& MCTree::selectChild(MCTSNode& node, int s) {
        const auto& children = node.getChildren();
        if (children.empty()) {
            throw std::logic_error("Cannot select a child from a childless node");
        }

        vector<std::pair<double, MCTSNode*>> scores;
        scores.reserve(children.size());

        for (const auto& child : children) {
            if (child->s_i == 0) {
                return *child;
            }

            const double score =
                child->averageReward() +
                explorationRate * std::sqrt(std::log1p(s) / child->s_i);
            scores.emplace_back(score, child.get());
        }

        const auto best =
            std::max_element(scores.begin(), scores.end(),
                    [](const std::pair<double, MCTSNode*>& a,
                        const std::pair<double, MCTSNode*>& b) {
                    return a.first < b.first;
                    });

        return *best->second;
    }

bool probeImmediateWin(Board& board, const Move& move, int player,
        int nextPlayer) {
    const int tieCount = board.tieCount;
    const int blackCount = board.blackCount;
    const int whiteCount = board.whiteCount;

    board.makeMove(move, player);
    const bool won = board.tieCount < board.tieMax &&
        MCTree::cachedGetAllPossibleMoves(board, nextPlayer).empty();
    board.Undo();

    board.tieCount = tieCount;
    board.blackCount = blackCount;
    board.whiteCount = whiteCount;
    return won;
}

int MCTree::rollout(const MCTSNode& node) {
    if (node.isTerminal()) {
        return node.getResult();
    }

    Board simBoard{node.getBoard()};
    int currentPlayer{node.getMovingPlayer()};

    while (true) {
        if (simBoard.tieCount >= simBoard.tieMax)
            return DRAW;

        vector<Move> moves{};
        for (const auto& group : MCTree::cachedGetAllPossibleMoves(simBoard, currentPlayer)) {
            moves.insert(moves.end(), group.begin(), group.end());
        }

        const int nextPlayer = oppositePlayer(currentPlayer);
        if (moves.empty()) {
            return nextPlayer;
        }

        for (const Move& candidate : moves) {
            if (probeImmediateWin(simBoard, candidate, currentPlayer, nextPlayer)) {
                return currentPlayer;
            }
        }

        // Pick uniformly across all legal moves.
        auto gen = std::mt19937(std::random_device{}());
        std::uniform_int_distribution<size_t> pick(0, moves.size() - 1);
        const Move& move = moves[pick(gen)];
        simBoard.makeMove(move, currentPlayer);
        currentPlayer = nextPlayer;
    }
}

void MCTree::backpropagate(MCTSNode& node, int result) {
    if (result != BLACK_PLAYER && result != WHITE_PLAYER && result != DRAW) {
        throw invalid_argument("Result must be a valid player or DRAW");
    }

    MCTSNode* current = &node;
    while (current != nullptr) {
        const int rewardedPlayer =
            current->getParent() == nullptr
            ? player
            : oppositePlayer(current->getMovingPlayer());
        const double reward = result == DRAW             ? DRAW_REWARD
            : result == rewardedPlayer ? WIN_REWARD
            : LOSS_REWARD;
        current->recordReward(reward);
        current = current->getParent();
    }
}

Move MCTree::search(int simulations) {
    if (simulations <= 0)
        throw invalid_argument(
                "Simulations must be greater than or equal to zero.");

    if (root.isTerminal())
        throw std::logic_error("Cannot search a terminal position.");

    if (root.getChildren().empty() && root.unexpandedMoveCount() == 1)
        return root.getNextUnexpandedMove();

    for (int sim{}; sim < simulations; ++sim) {
        MCTSNode* node = &root;

        while (!node->isTerminal() && node->isFullyExpanded()) {
            node = &selectChild(*node, node->s_i);
        }

        if (!node->isTerminal()) {
            node = node->expandOne();
        }

        auto back = [this, node](){ backpropagate(*node, rollout(*node));};
        ThreadPool2 pool{};
        for (int i = 0; i < EVALUATIONS; i++) pool.enqueue(back);
    }

    const auto& children = root.getChildren();

    const auto best = std::max_element(
            children.begin(), children.end(),
            [](const std::unique_ptr<MCTSNode>& a,
                const std::unique_ptr<MCTSNode>& b) { return a->s_i < b->s_i; });

    return (*best)->getMove();
}

string MCTree::perfectBoardHash(Board& board){
    //Basically flatten the board into a string, i.e. hashable
    string state;
    state.reserve(board.board.size() * board.board[0].size() + 1);

    for (int i = 0; i < board.board.size(); i++){
        for (int j = 0; j < board.board[0].size(); j++){ 
            short s = 1; //Insurance against adding the null charecter
            if (board.board[i][j].color=="B") s += 2; 
            if (board.board[i][j].color=="W") s += 4; 
            if (board.board[i][j].isKing) s += 8;
            state += (char) s;
        }
    }
    return state;
}

unordered_map<string, vector<vector<Move>>> MCTree::moveCache{};
int MCTree::b = 0;
mutex MCTree::r{};
mutex MCTree::g{};

void MCTree::read_lock() {
    MCTree::r.lock();
    MCTree::b++;
    if (MCTree::b == 1) MCTree::g.lock();
    MCTree::r.unlock();
}
void MCTree::read_unlock() {
    MCTree::r.lock();
    MCTree::b--;
    if (MCTree::b == 0) MCTree::g.unlock();
    MCTree::r.unlock();
}
void MCTree::write_lock() {MCTree::g.lock();}
void MCTree::write_unlock() {MCTree::g.unlock();}

vector<vector<Move>> MCTree::cachedGetAllPossibleMoves(Board& board, int player){
    if (CACHE_ON){
        string key{perfectBoardHash(board) + (char) player}; //player is either 1 or 2 

        MCTree::read_lock();
        if (MCTree::moveCache.count(key)){
            auto move = MCTree::moveCache[key];
            MCTree::read_unlock();
            return move;
        }
        MCTree::read_unlock();
        auto moves = board.getAllPossibleMoves(player);
        MCTree::write_lock();
        MCTree::moveCache[key] = moves;
        MCTree::write_unlock();
        return moves;
    } else {
        return board.getAllPossibleMoves(player);
    }
}


ThreadPool2::ThreadPool2(int num_threads){
    stop = false;
    tasks = std::queue<std::function<void()>>();
    for (int i = 0; i<num_threads; i++){
        threads.push_back(std::thread([this]{
                    while (true){
                    queue_mutex.lock();
                    std::function<void()> func;
                    if (!tasks.empty()){
                    func = tasks.front();
                    tasks.pop();
                    } else {
                    if (stop) {
                    queue_mutex.unlock();
                    return;
                    }
                    }
                    queue_mutex.unlock();
                    if (func) func(); 
                    }            
                    }));
    }
}

ThreadPool2::~ThreadPool2(){
    stop = true;
    for (int i = 0; i < threads.size(); i++){
        threads[i].join();
    }
}
void ThreadPool2::enqueue(std::function<void()> func){
    queue_mutex.lock();
    tasks.push(func);
    queue_mutex.unlock();

}

bool ThreadPool2::empty(){
    return tasks.empty();
}

