#include "parser.hpp"
#include <string>
#include <vector>

// tokens -> ParsedCommand
// [echo, hi, >, f.txt] -> args = [echo, hi], outputFile = f.txt
ParsedCommand parse(const std::vector<std::string>& tokens) {
  ParsedCommand cmd;

  for (std::size_t i = 0; i < tokens.size(); i++) {
    const std::string& token = tokens[i];

    if (token == "|") {
      cmd.error = "Pipes arent supported yet";
      return cmd;
    }

    if (token == ">" || token == ">>" || token == "<") {
      // the next token is the file name
      if (i + 1 >= tokens.size()) {
        cmd.error = "Expected a file name after " + token;
        return cmd;
      }

      const std::string& fileName = tokens[i + 1];

      if (token == "<") {
        cmd.inputFile = fileName;
      }
      else {
        cmd.outputFile = fileName;
        cmd.appendMode = (token == ">>");
      }

      i++; // skip the file name
      continue;
    }

    // normal word
    cmd.args.emplace_back(token);
  }

  return cmd;
}
