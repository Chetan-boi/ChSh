#pragma once
#include <cstdlib>
#include <filesystem>

// Returns $HOME, or "/" if HOME isn't set (so we don't crash on nullptr).
inline std::filesystem::path findHome() {
  const char *env = std::getenv("HOME");
  if (env == nullptr) {
    return "/";
  }
  return env;
}

// `inline` = every .cpp file shares this one variable.
inline const std::filesystem::path home = findHome();
inline const std::filesystem::path historyPath = home / ".ChSh_history";
