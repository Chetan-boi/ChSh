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
#include <string_view>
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

int runPipe(const ParsedCommand &first) {
  std::vector<pid_t> pids;
  int prevRead = -1;
  bool failed = false;

  for (const ParsedCommand *cmd = &first; cmd != nullptr;
       cmd = cmd->next.get()) {
    bool hasNext = cmd->op == Op::Pipe;
    int fds[2] = {-1, -1};

    if (hasNext && pipe(fds) == -1) {
      printError("Pipe Failed");
      failed = true;
      break;
    }

    pid_t pid = fork();
    if (pid == -1) {
      printError("Fork Failed");
      if (hasNext) {
        close(fds[0]);
        close(fds[1]);
      }
      failed = true;
      break;
    }

    if (pid == 0) {
      if (prevRead != -1) {
        if (dup2(prevRead, STDIN_FILENO) == -1) {
          printError("dup2 Failed");
          _exit(1);
        }
        close(prevRead);
      }
      if (hasNext) {
        if (dup2(fds[1], STDOUT_FILENO) == -1) {
          printError("dup2 Failed");
          _exit(1);
        }
        close(fds[0]);
        close(fds[1]);
      }
      runChild(*cmd);
    }

    pids.push_back(pid);
    if (prevRead != -1) {
      close(prevRead);
      prevRead = -1;
    }
    if (hasNext) {
      close(fds[1]);
      prevRead = fds[0];
    } else {
      break;
    }
  }

  if (prevRead != -1) {
    close(prevRead);
  }

  int status = 0;
  for (pid_t pid : pids) {
    waitpid(pid, &status, 0);
  }

  if (failed) {
    return 1;
  }

  if (WIFEXITED(status)) {
    return WEXITSTATUS(status);
  }
  if (WIFSIGNALED(status)) {
    return 128 + WTERMSIG(status);
  }
  return 1;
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

  if (commandType == "export") {
    if (command.size() < 2) {
      printError("Usage: export NAME=value");
      return 1;
    }

    const std::string &text = command[1]; // name=chetan
    std::size_t pos = text.find("=");
    if (pos == std::string_view::npos || pos == 0) {
      printError("Usage: export NAME=value");
      return 1;
    }
    std::string name = text.substr(0, pos);
    std::string value = text.substr(pos + 1);
    setenv(name.c_str(), value.c_str(), 1);
    return 0;
  }

  if (commandType == "exit") {
    std::cout << "You typed exit\nByee!" << std::endl;
    exit(0);
  }

  return 1;
}
} // namespace ShellCommands

int executeCommand(ParsedCommand &parsed, Op before, int status) {
  if (!parsed.error.empty()) {
    printError(parsed.error);
    return 1;
  }

  if (parsed.args.empty()) {
    printError("Please Enter a command");
    return 1;
  }

  bool skip =
      (before == Op::And && status != 0) || (before == Op::Or && status == 0);

  if (skip)
    return status;

  std::string_view cmd = parsed.args[0];
  bool isBuiltin = (cmd == "cd" || cmd == "history" || cmd == "pwd" ||
                    cmd == "exit" || cmd == "export");

  if (parsed.op == Op::Pipe) {
    status = ShellCommands::runPipe(parsed);
  } else if (!isBuiltin) {
    status = ShellCommands::runBinary(parsed);
  } else {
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

    status = ShellCommands::runBuiltin(parsed.args);

    if (savedStdout != -1) {
      std::cout.flush();
      dup2(savedStdout, STDOUT_FILENO);
      close(savedStdout);
    }
  }

  ParsedCommand *last = &parsed;

  // runPipe already runs a | b | c till c so, u match
  while (last->op == Op::Pipe)
    last = last->next.get();

  if (!last->next)
    return status;
  return executeCommand(*last->next, last->op, status);
}
