#ifndef BENCHMARKING_UTILS
#define BENCHMARKING_UTILS

#include <filesystem>

const std::filesystem::directory_entry DEFAULT_TEST_DIR 
{std::filesystem::path ("/tmp/Group16Compsci161TestDir")};

std::filesystem::directory_entry create_uncontested_tmp_dir();

#endif
