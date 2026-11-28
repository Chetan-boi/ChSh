# pragma once
#include <string>
#include <vector>

// "echo hi > f.txt" -> args = [echo, hi], outputFile = "f.txt", appendMode = false
struct ParsedCommand {
  std::vector<std::string> args;
  std::string inputFile;
  std::string outputFile;
  bool appendMode = false;
  std::string error; // empty = no error
};

ParsedCommand parse(const std::vector<std::string>& tokens);
