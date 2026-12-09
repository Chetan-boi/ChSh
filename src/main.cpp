#include "executor.hpp"
#include "lexer.hpp"
#include "utils.hpp"
#include <csignal>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <vector>

std::string parsedToString(std::vector<std::string> args) {
  std::string temp;
  for (auto i : args) {
    temp += i;
    temp += ' ';
  }
  return temp;
}

[[noreturn]] int main() {
  bool prevCommandStatus = false;
  std::ofstream outFile;
  outFile.open(historyPath, std::ios::app);
  signal(SIGINT, SIG_IGN); // Ignore SIGINT
  while (true) {
    std::vector<std::string> tokens = getInput(prevCommandStatus); // lexer
    ParsedCommand parsedCommand = parse(tokens);                   // parser

    int commandStatus = executeCommand(parsedCommand); // executor

    if (commandStatus == 0) {
      prevCommandStatus = false;
      outFile << parsedToString(tokens) << std::endl;
      outFile.flush();
    } else if (commandStatus == 1) {
      prevCommandStatus = true;
    }

    std::cout << '\n' << std::endl;
  }
}
