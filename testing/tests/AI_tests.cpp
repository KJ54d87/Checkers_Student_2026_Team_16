#include <cstdlib> 
#include <fstream> 
#include <string> 
#include <thread>
#include <future>
#include <iostream>
#include <chrono>
#include "Board.h"
#include "StudentAI.h"
#include <gtest/gtest.h>
#include "ThreadPool.h"
#include <filesystem>
#include "Utils.h"
#include "Benchmark.h"

const double expectedWinrate = 0.6;

namespace fs = std::filesystem;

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

TEST(AItest, GoodVsOur) {
    double winrateOurVsAverage = calcWinrate(goodAI, ourAI, cores, 2);
    EXPECT_GE(winrateOurVsAverage, expectedWinrate) << "Our AI vs AverageAI \
        failed"; 
}

TEST(AI_benchmark, perfAI){
    
}
