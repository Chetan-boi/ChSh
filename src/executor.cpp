#include "executor.hpp"
#include "utils.hpp"
#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <sys/time.h>
#include <sys/wait.h>
#include <unistd.h>
#include <vector>
#include <csignal>

// namespace {
  // ParsedCommand parseRedirection(const std::vector<std::string>& tokens) {
    // ParsedCommand cmd;
    // for (size_t i = 0; i < tokens.size(); ++i) {

    // }
  // }
// }

using Command = std::vector<std::string>;
using Output = std::string;
using Directory = std::string;

std::string command_output;
namespace {
  bool shouldSave = false;
  bool wasSuccessfull = false;
}

namespace ShellCommands {
  Output cd(const Directory dir, Directory &prevDir) {
    try {
      const auto temp = std::filesystem::current_path();
      std::filesystem::current_path(dir);
      prevDir = temp;
      return "Switched Dir";
    } catch (const std::exception &e) {
      return e.what();
    }
  }

  int runBinary(const Command &command) {
    int fd[2];
    pipe(fd);
    pid_t pid = fork();
    if (pid == -1) {
      printError("fork failed");
      close(fd[1]);
      close(fd[0]);
      return 1;
    }

    if (pid > 0) { // parent
      int status = 0;

      if (shouldSave) {
        close(fd[1]);
        char buffer[4096];
        ssize_t bytesRead;

        while ((bytesRead = read(fd[0], buffer, sizeof(buffer))) > 0) {
          command_output.append(buffer, bytesRead);
        }

        close(fd[0]);
        waitpid(pid, &status, 0);

        if (WIFEXITED(status)) {
          if (WEXITSTATUS(status))
            return 1;
          return 0;
        }
        return 1;
      }
      waitpid(pid, &status, 0);
      close(fd[1]);
      close(fd[0]);

      if (WIFEXITED(status)) {
        if (WEXITSTATUS(status))
          return 1;
        return 0;
      }
    }

    if (pid == 0) { // child
      signal(SIGINT, SIG_DFL); // Kill the process not the shell
      std::vector<char *> args;

      for (const auto &arg : command) {
        args.emplace_back(const_cast<char *>(arg.c_str()));
      }
      args.emplace_back(nullptr);
      if (shouldSave) {

        close(fd[0]);
        dup2(fd[1], STDOUT_FILENO);

        close(fd[1]);
        execvp(args[0], args.data());

        printError("Command not found: " + command[0]);
        exit(EXIT_FAILURE);
      }

      execvp(args[0], args.data());

      printError("Command not found: " + command[0]);
      exit(EXIT_FAILURE);
    }
    return 1;
}

  int writeToFile(const std::string& FileName,const std::string& op) {

    std::ofstream outputFile;
    if (op == ">>") {
      outputFile.open(FileName,std::ios::app);
    }

    else if (op == ">") {
    outputFile.open(FileName);
    }

    if (!outputFile.is_open()) {
      printError("Error opening file: " + FileName);
      return 1;
    }
    outputFile << '\n'
               << command_output
               << std::endl;

    outputFile.close();
    return 0;
  }
} // namespace ShellCommands

int executeCommand(Command &command) {
  command_output = "";
  shouldSave = false;

  if (command.empty()) {
    printError("Please Enter a command");
    return 1;
  }

  auto found =
      std::find_if(command.begin(), command.end(), [](const std::string &s) {
        return s == "<" || s == ">" || s == "|" || s == ">>";
      });

  std::string op;
  Command toRight;

  if (found != command.end()) { // [ls,>,>,main.cpp]
    shouldSave = true;
    int pos = std::distance(command.begin(), found); // 1
    op = command[pos];
    Command tempToRight(command.begin() + pos + 1, command.end());
    Command tempToLeft(command.begin(), command.begin() + pos);
    toRight = tempToRight;
    command = tempToLeft;
  }

  auto commandType = command[0];
  static Directory prevDir;

  if (commandType == "cd") {
    if (command.size() == 1) {
      if (prevDir.empty()) {
        printError("No Prev directory Found");
        return 1;
      }
        std::string result = ShellCommands::cd(prevDir, prevDir);
        if (result != "Switched Dir") {
          printError(result);
          return 1;
        }
        std::cout << result;
        return 0;
    }

    if (command[1].starts_with('~')) {
      command[1].replace(0,1,home);
    }

    std::string result = ShellCommands::cd(command[1], prevDir);
    if (result != "Switched Dir") {
      printError(result);
      return 1;
    }

    return 0;
  }

  else if (commandType == "history") {
    std::ifstream historyFile(historyPath);
    if (!historyFile.is_open()) {
      printError("Error opening history file");
      return 1;
    }
    std::string line;
    while (std::getline(historyFile, line)) {
      std::cout << line << std::endl;
    }
    return 0;
  }
  else if (commandType == "pwd") {
    if (shouldSave) {
      command_output = std::filesystem::current_path().string() + "\n";
    } else {
      std::cout << std::filesystem::current_path().string() << std::endl;
    }
    wasSuccessfull = false;
  }

  else if (commandType == "exit") {
    std::cout << "You typed exit\nByee!" << std::endl;
    exit(0);
  }

  else {
    wasSuccessfull = ShellCommands::runBinary(command);
  }

  if (op == ">" || op == ">>") {
    return ShellCommands::writeToFile(toRight[0],op);
  }

  if (!wasSuccessfull)
    return 0;
  return 1;
}
