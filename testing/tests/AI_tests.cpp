#include <cstdlib> 
#include <fstream> 
#include <string> 
#include <thread>
#include <future>
#include <iostream>
#include <stdexcept>
#include <chrono>
#include "Board.h"
#include "StudentAI.h"
#include <gtest/gtest.h>
#include "ThreadPool.h"
#include <filesystem>

const std::string commandStart("cd ../Tools/ && python3 AI_Runner.py 8 8 3 \
l ");
const std::string commandEnd(" | grep -E \"Tie|player\" > ");
const std::string logFile("log");
const std::string randomAI("Sample_AIs/Random_AI/main.py"); 
const std::string poorAI("Sample_AIs/Poor_AI/main.py"); 
const std::string averageAI("Sample_AIs/Average_AI/main.py"); 
const std::string goodAI("Sample_AIs/Good_AI/main.py"); 
const std::string ourAI("../testing/build/OurAI");
const int trials = 30;
const int cores = std::thread::hardware_concurrency();
//const int cores = 2;

const double expectedWinrate = 0.6;

namespace fs = std::filesystem;

std::filesystem::directory_entry DEFAULT_TEST_DIR 
{std::filesystem::path ("/tmp/Group16Compsci161TestDir")};

std::filesystem::directory_entry create_uncontested_tmp_dir(){
    std::filesystem::directory_entry new_tmp_dir{DEFAULT_TEST_DIR}; 
    int filler = 1;

    while (!std::filesystem::create_directory(new_tmp_dir)){
        //Cursed one liner to generate alternative directories
        new_tmp_dir.replace_filename(
                std::filesystem::path{
                DEFAULT_TEST_DIR.path().string() + std::to_string(filler++)
                });
    }
    return new_tmp_dir;
}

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

bool simulate_game(std::string AI_1, std::string AI_2, int expected_winner=1){
    fs::directory_entry tmp_dir = create_uncontested_tmp_dir();
    std::system(buildCommand(AI_1, AI_2, tmp_dir).c_str());
    std::ifstream log(tmp_dir.path() / logFile);
    std::string result; 
    if (log.is_open()){
        std::getline(log, result);
    }

    if (expected_winner == 1 && result == std::string("player 1 wins")) return true;
    if (expected_winner == 2 && result == std::string("player 2 wins")) return true;
    std::cout<<expected_winner<<" "<<result<<std::endl;
    return false;
}

double calcWinrate(std::string AI_1, std::string AI_2, const int trials, int expected_winner=1) {

    if (expected_winner != 1 && expected_winner != 2) throw range_error("Called with an expected winner that is not 1 or 2");
    if (cores == 0){ 
        int winCount = 0;
        for (int i = 0; i < trials; i++){
            if (simulate_game(AI_1, AI_2, expected_winner)) winCount++;
        } 
        return static_cast<double>(winCount)/trials; 
    } else {
        int winCount = 0;
        vector<std::future<bool>> results;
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

TEST(AIBenchmark, ThreadedIsFasterThanSerial) {
    const auto startSerial = std::chrono::steady_clock::now();
    double winrateRandomVsOur = calcWinrate(randomAI, ourAI, 1, 2);
    winrateRandomVsOur = calcWinrate(randomAI, ourAI, 1, 2);
    const auto endSerial = std::chrono::steady_clock::now();

    const auto startConcurrent = std::chrono::steady_clock::now();
    winrateRandomVsOur = calcWinrate(randomAI, ourAI, 2, 2);
    const auto endConcurrent = std::chrono::steady_clock::now();

    auto serialTime = endSerial - startSerial;
    auto concurrentTime = endConcurrent - startConcurrent;

    EXPECT_LE(concurrentTime.count(), serialTime.count());
    std::cout<<std::endl<<static_cast<double>(serialTime.count())/concurrentTime.count()<<" speedup"<<std::endl;
}

TEST(AItest, RandomVsOur) {
    double winrateRandomVsOur = calcWinrate(randomAI, ourAI, cores, 2);
    EXPECT_GE(winrateRandomVsOur, expectedWinrate) << "Random AI vs Our AI \
        failed"; 
}
TEST(AItest, OurVsRandom) {
    double winrateOurVsRandom = calcWinrate(ourAI, randomAI, cores);
    EXPECT_GE(winrateOurVsRandom, expectedWinrate) << "Our AI vs Random AI \
        failed"; 
}

TEST(AItest, OurVsPoor) {
    double winrateOurVsPoor = calcWinrate(ourAI, poorAI, cores);
    EXPECT_GE(winrateOurVsPoor, expectedWinrate) << "Our AI vs Poor AI \
        failed"; 
}

TEST(AItest, PoorVsOurs) {
    double winrateOurVsPoor = calcWinrate(poorAI, ourAI, cores, 2);
    EXPECT_GE(winrateOurVsPoor, expectedWinrate) << "Our AI vs Poor AI \
        failed"; 
}

TEST(AItest, OurVsAverage) {
    double winrateOurVsAverage = calcWinrate(ourAI, averageAI, cores);
    EXPECT_GE(winrateOurVsAverage, expectedWinrate) << "Our AI vs AverageAI \
        failed"; 

}
TEST(AItest, AverageVsOur) {
    double winrateOurVsAverage = calcWinrate(averageAI, ourAI, cores, 2);
    EXPECT_GE(winrateOurVsAverage, expectedWinrate) << "Our AI vs AverageAI \
        failed"; 
}
