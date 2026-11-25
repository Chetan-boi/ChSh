#pragma once
#include <iostream>
#include <string>

// Prints an error message to stderr in red.
// "\033[31m" tells the terminal "start red", "\033[0m" means "back to normal".
inline void printError(const std::string &message) {
  std::cerr << "\033[31m" << message << "\033[0m" << '\n';
}
