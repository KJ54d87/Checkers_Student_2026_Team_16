#include "Benchmark.h"
#include "ThreadPool.h"
#include "Utils.h"
#include <cstdlib>
#include <fstream>
#include <stdexcept>
#include <vector>
#include <future>

namespace fs = std::filesystem;

std::string buildCommand(std::string AI_1, std::string AI_2, 
    fs::directory_entry logDir){
    std::string command(commandStart);
    command.reserve(AI_1.size() + 1 + AI_2.size() + commandEnd.size());
    command.append(AI_1);
    command.append(" ");
    command.append(AI_2);
    command.append(commandEnd);
    command.append(logDir.path() / logFile);
    return command;
}

bool simulate_game(std::string AI_1, std::string AI_2, int expected_winner){
    fs::directory_entry tmp_dir = create_uncontested_tmp_dir();
    std::system(buildCommand(AI_1, AI_2, tmp_dir).c_str());
    std::ifstream log(tmp_dir.path() / logFile);
    std::string result; 
    if (log.is_open()){
        std::getline(log, result);
    }
    if (result == "TimeoutError") throw result;

    if (expected_winner == 1 && result == std::string("player 1 wins")) return true;
    if (expected_winner == 2 && result == std::string("player 2 wins")) return true;
    //std::cout<<expected_winner<<" "<<result<<std::endl;
    return false;
}

double calcWinrate(std::string AI_1, std::string AI_2, const int trials, int expected_winner) {

    if (expected_winner != 1 && expected_winner != 2) throw std::range_error("Called with an expected winner that is not 1 or 2");
    if (cores == 0){ 
        int winCount = 0;
        for (int i = 0; i < trials; i++){
            if (simulate_game(AI_1, AI_2, expected_winner)) winCount++;
        } 
        return static_cast<double>(winCount)/trials; 
    } else {
        int winCount = 0;
        std::vector<std::future<bool>> results;
        {
            ThreadPool pool;
            for (int i = 0; i < trials; i++){
                std::packaged_task<bool(std::string,std::string,int)>
                    task{&simulate_game};
                results.push_back(task.get_future());
                pool.enqueue([t = std::make_shared<std::packaged_task<bool(
                    std::string, std::string, int)>>(std::move(task)),   
                    AI_1, AI_2, expected_winner](){
                    (*t)(AI_1, AI_2, expected_winner);});
            }
        }
        for (int i = 0; i < trials; i++){
            if (results[i].get()) winCount++;
        }
        return static_cast<double>(winCount)/trials; 
    }
}
