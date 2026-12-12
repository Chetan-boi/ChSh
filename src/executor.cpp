#include "executor.hpp"
#include "parser.hpp"
#include "utils.hpp"
#include <csignal>
#include <cstdlib>
#include <exception>
#include <fcntl.h>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <sys/time.h>
#include <sys/wait.h>
#include <unistd.h>
#include <vector>

using Command = std::vector<std::string>;

using Directory = std::string;

namespace {
int openOutputFile(const std::string &outputFile, bool appendMode) {
  int flags = O_WRONLY | O_CREAT | (appendMode ? O_APPEND : O_TRUNC);
  int fd = open(outputFile.c_str(), flags, 0644);
  if (fd == -1)
    printError("Error opening output file : " + outputFile);
  return fd;
}

int openInputFile(const std::string &inputFile) {
  int fd = open(inputFile.c_str(), O_RDONLY);
  if (fd == -1) {
    printError("Error opening input file: " + inputFile);
  }
  return fd;
}
} // namespace

namespace ShellCommands {
int cd(const Directory &dir, Directory &prevDir) {
  try {
    const auto temp = std::filesystem::current_path();
    std::filesystem::current_path(dir);
    prevDir = temp;
    return 0;
  } catch (const std::exception &e) {
    printError(e.what());
    return 1;
  }
}

void runChild(const ParsedCommand &parsed) {
  signal(SIGINT, SIG_DFL);
  if (!parsed.inputFile.empty()) {
    int inFd = openInputFile(parsed.inputFile);
    if (inFd == -1) {
      exit(EXIT_FAILURE);
    }
    if (dup2(inFd, STDIN_FILENO) == -1) {
      printError("dup2 failed on stdin");
      close(inFd);
      exit(EXIT_FAILURE);
    }
    close(inFd);
  }

  if (!parsed.outputFile.empty()) {
    int outFd = openOutputFile(parsed.outputFile, parsed.appendMode);
    if (outFd == -1) {
      exit(EXIT_FAILURE);
    }
    if (dup2(outFd, STDOUT_FILENO) == -1) {
      printError("dup2 failed on stdout");
      close(outFd);
      exit(EXIT_FAILURE);
    }
    close(outFd);
  }

  std::vector<char *> args;
  args.reserve(parsed.args.size() + 1);
  for (const auto &arg : parsed.args) {
    args.emplace_back(const_cast<char *>(arg.c_str()));
  }
  args.emplace_back(nullptr);

  execvp(args[0], args.data());

  printError("Command not found: " + parsed.args[0]);
  exit(127);
}

int runBinary(const ParsedCommand &parsed) {
  pid_t pid = fork();
  if (pid == -1) {
    printError("Fork Failed");
    return 1;
  }

  if (pid == 0) {
    runChild(parsed);
  }

  // parent
  int status = 0;
  if (waitpid(pid, &status, 0) == -1) {
    printError("waitpid failed");
    return 1;
  }

  if (WIFEXITED(status)) {
    return WEXITSTATUS(status);
  }
  return 1;
}

int runPipe(const ParsedCommand &left, const ParsedCommand &right) {
  int fds[2];
  if (pipe(fds) == -1) {
    printError("Pipe Failed");
    return 1;
  }
  pid_t leftPid = fork();
  if (leftPid == 0) {
    // TODO: dup2 so STDOUT_FILENO goes into the write end
    // TODO: close both fds
    // TODO: runChild(left)
  }

  pid_t rightPid = fork();
  if (rightPid == 0) {
    // TODO: but STDIN_FILENO comes from the read end, and run right
  }

  // TODO: parent: close both fds, or cat waits forever
  // TODO: waitpid for leftPid, then rightPid
  // TODO: return the right command's exit code, like runBinary does
}

int runBuiltin(Command &command) {
  const auto &commandType = command[0];
  static Directory prevDir;

  if (commandType == "cd") {
    if (command.size() == 1) {
      return cd(home.string(), prevDir);
    }
    if (command[1] == "-") {
      if (prevDir.empty()) {
        printError("No previous directory found");
        return 1;
      }
      std::cout << prevDir << std::endl;
      return cd(prevDir, prevDir);
    }
    if (command[1].starts_with('~')) {
      command[1].replace(0, 1, home.string());
    }
    return cd(command[1], prevDir);
  }

  if (commandType == "history") {
    std::ifstream historyFile(historyPath);
    if (!historyFile.is_open()) {
      printError("Error opening history file");
      return 1;
    }
    std::string line;
    while (std::getline(historyFile, line)) {
      std::cout << line << '\n';
    }
    std::cout.flush();
    return 0;
  }

  if (commandType == "pwd") {
    std::cout << std::filesystem::current_path().string() << std::endl;
    return 0;
  }

  if (commandType == "exit") {
    std::cout << "You typed exit\nByee!" << std::endl;
    exit(0);
  }

  return 1;
}
} // namespace ShellCommands

int executeCommand(ParsedCommand &parsed) {
  if (!parsed.error.empty()) {
    printError(parsed.error);
    return 1;
  }

  if (parsed.args.empty()) {
    printError("Please Enter a command");
    return 1;
  }

  if (parsed.next) {
    return ShellCommands::runPipe(parsed, *parsed.next);
  }

  const auto &cmd = parsed.args[0];
  bool isBuiltin =
      (cmd == "cd" || cmd == "history" || cmd == "pwd" || cmd == "exit");

  if (!isBuiltin) {
    return ShellCommands::runBinary(parsed);
  }

  int savedStdout = -1;
  if (!parsed.outputFile.empty()) {
    savedStdout = dup(STDOUT_FILENO);
    if (savedStdout == -1) {
      printError("dup failed");
      return 1;
    }

    int outFd = openOutputFile(parsed.outputFile, parsed.appendMode);
    if (outFd == -1) {
      close(savedStdout);
      return 1;
    }

    if (dup2(outFd, STDOUT_FILENO) == -1) {
      printError("dup2 failed");
      close(outFd);
      close(savedStdout);
      return 1;
    }
    close(outFd);
  }

  int result = ShellCommands::runBuiltin(parsed.args);

  if (savedStdout != -1) {
    std::cout.flush();
    dup2(savedStdout, STDOUT_FILENO);
    close(savedStdout);
  }

  return result;
}
