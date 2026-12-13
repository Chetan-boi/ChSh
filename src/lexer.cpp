#include "utils.hpp"
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <string>
#include <string_view>
#include <vector>
// #include <optional>
// #include <sstream>

constexpr std::string_view ops = "<>|;&";

std::ostream &operator<<(std::ostream &out,
                         const std::vector<std::string> &arr) {
  for (auto i : arr) {
    out << i << '\n';
  }
  return out;
}

std::string getCurrentDir() {
  std::string dir = std::filesystem::current_path();
  const std::string homePath = home.string();

  if (dir.starts_with(homePath)) {
    dir.replace(0, homePath.length(), "~");
    return dir;
  }

  return dir;
}

std::vector<std::string> getInput(bool prevCommandStatus) {
  if (prevCommandStatus)
    std::cout << "\033[31m";
  std::cout << '[' << getCurrentDir() << "] >> ";
  if (prevCommandStatus)
    std::cout << "\033[0m";

  std::string enteredCommand;
  if (!std::getline(std::cin, enteredCommand)) {
    if (std::cin.eof()) {
      std::cout << "\n\n";
      std::exit(0);
    }
    printError("\n\nFailed to get input!!");
    std::exit(1);
  }

  std::string readWord;
  std::vector<std::string> command;
  bool isQuote = false;
  for (std::size_t i{}; i < enteredCommand.length() + 1; i++) {
    char c = enteredCommand[i];

    char next = enteredCommand[i + 1];
    bool tildeEnds =
        (next == '/' || next == ' ' || next == '\0'); // only if its ~ or ~/
    if (c == '~' && !isQuote && readWord.empty() && tildeEnds) {
      readWord += home;
      continue;
    }

    if (c == '$') {
      std::string name;
      while (std::isalnum(enteredCommand[i + 1])) {
        name += enteredCommand[i + 1];
        i++;
      }

      const char *value = getenv(name.c_str());
      if (value != nullptr)
        readWord += value;
      continue;
    }

    if (!isQuote && ops.find(c) != std::string_view::npos) {
      if (!readWord.empty()) {
        command.emplace_back(readWord);
        readWord = "";
      }
      if (c == '>' && enteredCommand[i + 1] == '>') {
        command.emplace_back(">>");
        i++;
      } else if (c == '|' && enteredCommand[i + 1] == '|') {
        command.emplace_back("||");
        i++;
      } else if (c == '&' && enteredCommand[i + 1] == '&') {
        command.emplace_back("&&");
        i++;
      } else {
        command.emplace_back(std::string(1, c));
      }
      continue;
    }

    if ((c == ' ' || c == '\0') && !isQuote) {
      if (!readWord.empty()) {
        command.emplace_back(readWord);
        readWord = "";
      }
      continue;
    }
    if (!c)
      continue;
    if (c == '"') {
      isQuote = !isQuote;
      continue;
    }
    readWord += c;
  }

  return command;
}
