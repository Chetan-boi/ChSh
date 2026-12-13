#pragma once
#include <memory>
#include <string>
#include <vector>

// "cat app.log | grep 'ERROR' > errors.txt" -> args = [cat, app.log],
// outputFile = None, appendMode = false

// Next -> args = [grep, ERROR], outputFile = errors.txt, appendMode = false,
// Next = None
struct ParsedCommand {
  std::vector<std::string> args;
  std::string inputFile;
  std::string outputFile;
  bool appendMode = false;
  std::string error; // empty = no error
  std::shared_ptr<ParsedCommand> next;
};

ParsedCommand parse(const std::vector<std::string> &tokens);
