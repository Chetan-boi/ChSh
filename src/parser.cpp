#include "parser.hpp"
#include <memory>
#include <string>
#include <vector>

// true if s is one of the shell operators
bool isOperator(const std::string &s) {
  return s == ">" || s == ">>" || s == "<" || s == "|" || s == ";" ||
         s == "&&" || s == "||";
}

ParsedCommand parse(const std::vector<std::string> &tokens) {
  ParsedCommand cmd;

  for (std::size_t i = 0; i < tokens.size(); i++) {
    const std::string &token = tokens[i];

    if (token == "|" || token == "&&" || token == "||" || token == ";") {
      if (cmd.args.empty()) {
        cmd.error = "Expected a command before " + token;
        return cmd;
      } else if (i + 1 >= tokens.size()) {
        if (token != ";")
          cmd.error = "Expected a command after " + token;
        return cmd;
      }
      std::vector<std::string> rest(tokens.begin() + i + 1, tokens.end());

      cmd.next = std::make_shared<ParsedCommand>(parse(rest));

      cmd.error = cmd.next->error;

      if (token == "|")
        cmd.op = Op::Pipe;
      else if (token == "&&")
        cmd.op = Op::And;
      else if (token == "||")
        cmd.op = Op::Or;
      else
        cmd.op = Op::Semi;

      return cmd;
    }

    if (isOperator(token)) { // >, >> or <
      // the next token is the file name
      if (i + 1 >= tokens.size()) {
        cmd.error = "Expected a file name after " + token;
        return cmd;
      }

      const std::string &fileName = tokens[i + 1];

      if (isOperator(fileName)) {
        cmd.error = "Parse error near " + fileName;
        return cmd;
      }

      if (token == "<") {
        cmd.inputFile = fileName;
      } else {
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
