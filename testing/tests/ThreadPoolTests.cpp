#include <thread>
#include <iostream>
#include <fstream>
#include "ThreadPool.h"
#include "Benchmark.h"
#include <gtest/gtest.h>

TEST(ThreadPooltest, constructs_empty) {
    ThreadPool pool{};
    EXPECT_TRUE(pool.empty());
}

TEST(ThreadPooltest, one_task) {
    ThreadPool pool{};
    int num = 0;
    std::mutex finished_mutex;
    finished_mutex.lock();

    pool.enqueue([&num, &finished_mutex](){++num; finished_mutex.unlock();});
    finished_mutex.lock();


    EXPECT_EQ(num, 1);
}

TEST(ThreadPooltest, multiple_tasks) {
    ThreadPool pool{};
    const int tasks = 10;
    int num = 0;
    std::mutex finished_mutex[tasks];
    
    for (int i = 0; i < tasks; i++){
        finished_mutex[i].lock();
        pool.enqueue([&num, &finished_mutex, i](){++num; finished_mutex[i].unlock();});
    }

    for (int i = 0; i < tasks; i++) finished_mutex[i].lock();

    EXPECT_EQ(num, tasks);
}

TEST(ThreadPoolBenchmark, decreasing_returns){
    //Record time to run each 
    std::ofstream perf_record("record.txt");
    if (!perf_record.is_open()) throw "Unable to open record.txt";
    perf_record.close();
    
    system("lscpu >> record.txt");
    system("uname -a  >> record.txt");

    perf_record.open("record.txt", std::ios_base::app);
    if (!perf_record.is_open()) throw "Unable to open record.txt";
        
    const auto startSerial = std::chrono::steady_clock::now();
    double winrateRandomVsOur = calcWinrate(randomAI, ourAI, 1, 2);
    const auto endSerial = std::chrono::steady_clock::now();
    //EXPECT_GE(winrateRandomVsOur, expectedWinrate) << "Random AI vs Our AI \
        failed"; 
}
