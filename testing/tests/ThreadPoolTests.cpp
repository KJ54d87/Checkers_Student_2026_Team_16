#include <thread>
#include <iostream>
#include <fstream>
#include "CreateAI.h"
#include "Utils.h"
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
    system("uptime  >> record.txt");

    perf_record.open("record.txt", std::ios_base::app);
    if (!perf_record.is_open()) throw "Unable to open record.txt";
    perf_record << "trials, time (M), winrate (vs random), uptime\n";

    std::ofstream file_creator("cpu_usage.txt");
    file_creator.close();

    for (int tasks = 1; tasks <= cores*2; tasks+=2){
        const auto start = std::chrono::system_clock::now();
        double winrateRandomVsOur = calcWinrate(ourAI, randomAI, tasks);
        const auto end = std::chrono::system_clock::now();
        auto time = end - start;

        perf_record << tasks << ", " 
            << std::chrono::duration_cast<std::chrono::minutes> (time).count()
            <<  ", " << winrateRandomVsOur << std::endl;

        std::cout << tasks << ", " 
            << std::chrono::duration_cast<std::chrono::minutes> (time).count()
            <<  ", " << winrateRandomVsOur << std::endl;
        system("uptime  >> cpu_usage.txt");
    }

    perf_record.close();
}

TEST(ThreadPoolBenchmark, increased_evals_wins){
    auto normal_AI_dir = create_uncontested_tmp_dir();
    auto dumb_AI_dir = create_uncontested_tmp_dir();

    fs::path normal_config_path = normal_AI_dir.path() / "config.txt";
    std::ofstream normal_config_file{normal_config_path};
    normal_config_file << "EVALUATIONS 2\n";
    normal_config_file.close();

    fs::path dumb_config_path = dumb_AI_dir.path() / "config.txt";
    std::ofstream dumb_config_file{dumb_config_path};
    dumb_config_file << "EVALUATIONS 1\n";
    dumb_config_file.close();

    create_AI(normal_AI_dir, "normal_AI", normal_config_path);
    create_AI(dumb_AI_dir, "dumb_AI", dumb_config_path);

    double winrate = calcWinrate(normal_AI_dir.path() / "main", 
            dumb_AI_dir.path() / "main", 3);

    EXPECT_GE(winrate, 0.6) << "AI with less evals somehow won?";
}

TEST(ThreadPoolBenchmark, balance_evals_vs_sims){
    std::ofstream perf_record("record.txt");
    if (!perf_record.is_open()) throw "Unable to open record.txt";
    perf_record.close();

    system("lscpu >> record.txt");
    system("uname -a  >> record.txt");
    system("uptime  >> record.txt");

    perf_record.open("record.txt", std::ios_base::app);
    if (!perf_record.is_open()) throw "Unable to open record.txt";
    perf_record << "trials, time (M), winrate (vs random), uptime\n";

    int max_evals=5;
    int max_sims=2000;

    perf_record.open("record.txt", std::ios_base::app);
    for (int evals = 1; evals <= max_evals; evals++){
        for (int sims = 250; sims <= max_sims; sims+=250){
            auto AI_dir = create_uncontested_tmp_dir();

            fs::path config_path = AI_dir.path() / "config.txt";
            std::ofstream config_file{config_path};
            config_file << "EVALUATIONS\n" << evals 
                        << "SIMULATIONS\n" << sims;
            config_file.close();

            create_AI(AI_dir, "normal_AI", config_path);
            
            try {
                [[maybe_unused]] double winrateOurVsPoor = calcWinrate(config_path / "main", randomAI, 1);
            } catch (const std::string& e){
                perf_record << evals << " " << sims << "failed\n";
                break;
            }
            perf_record << evals << " " << sims << "sucess\n";
        }
    }
    
    perf_record.close();
}
