#include <cstdlib> 
#include <string> 
#include <iostream>
#include <filesystem>

namespace fs = std::filesystem;

const std::filesystem::directory_entry source_directory{std::filesystem::path( 
     "../src/checkers-cpp")};
const std::filesystem::directory_entry temp{"/tmp"};

void create_AI(std::filesystem::directory_entry location, 
     std::string name, std::filesystem::path config);
