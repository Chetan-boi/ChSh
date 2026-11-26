#pragma once
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <string>

inline std::filesystem::path findHome() {
  const char *env = std::getenv("HOME");
  if (env == nullptr) {
    return "/";
  }
  return env;
}

inline void printError(const std::string& message) {
    std::cerr << "\033[31m" << message << "\033[0m\n";
}

inline const std::filesystem::path home = findHome();
inline const std::filesystem::path historyPath = home / ".ChSh_history";
