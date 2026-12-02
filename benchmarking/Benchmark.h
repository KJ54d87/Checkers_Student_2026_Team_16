#ifndef BENCHMARKING
#define BENCHMARKING

#include <filesystem>
#include <string>
#include <thread>

namespace fs = std::filesystem;

const std::string commandStart("cd ../Tools/ && python3 AI_Runner.py 8 8 3 \
l ");
const std::string commandEnd(" | grep -E \"Tie|player|TimeoutError\" > ");
const std::string logFile("log");
const std::string randomAI("Sample_AIs/Random_AI/main.py"); 
const std::string poorAI("Sample_AIs/Poor_AI/main.py"); 
const std::string averageAI("Sample_AIs/Average_AI/main.py"); 
const std::string goodAI("Sample_AIs/Good_AI/main.py"); 
const std::string ourAI("../testing/build/OurAI");
const int cores = std::thread::hardware_concurrency();

std::string buildCommand(std::string AI_1, std::string AI_2, 
    fs::directory_entry logDir);

bool simulate_game(std::string AI_1, std::string AI_2, int expected_winner=1);

double calcWinrate(std::string AI_1, std::string AI_2, const int trials, int expected_winner=1);


#endif
