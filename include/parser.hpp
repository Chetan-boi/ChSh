#pragma once
#include <memory>
#include <string>
#include <vector>

// "echo hi > f.txt" -> args = [echo, hi], outputFile = "f.txt", appendMode =
// false
struct ParsedCommand {
  std::vector<std::string> args;
  std::string inputFile;
  std::string outputFile;
  bool appendMode = false;
  std::string error; // empty = no error
  std::shared_ptr<ParsedCommand> next;
};

ParsedCommand parse(const std::vector<std::string> &tokens);
