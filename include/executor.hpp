#pragma once
#include "parser.hpp"

int executeCommand(ParsedCommand &parsed, Op before = Op::None, int status = 0);
