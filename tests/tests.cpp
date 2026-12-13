#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN

#include <string>
#include <vector>
#include <doctest/doctest.h>
#include "parser.hpp"

TEST_CASE("plain command with no redirection") {
    std::vector<std::string> test = {"echo","hi"};
    ParsedCommand ans = parse(test);

    CHECK(ans.args == std::vector<std::string>{"echo","hi"});
    CHECK(ans.outputFile.empty());
    CHECK(ans.inputFile.empty());
    CHECK(ans.error.empty());
}

// ---- 1. normal case ----

TEST_CASE("> sets outputFile") {
    std::vector<std::string> test = {"echo","hi",">","f.txt"};
    ParsedCommand ans = parse(test);

    CHECK(ans.args == std::vector<std::string>{"echo","hi"});
    CHECK(ans.outputFile == "f.txt");
    CHECK(ans.appendMode == false);
    CHECK(ans.error.empty());
}

TEST_CASE(">> sets outputFile and appendMode") {
    std::vector<std::string> test = {"echo","hi",">>","f.txt"};
    ParsedCommand ans = parse(test);

    CHECK(ans.args == std::vector<std::string>{"echo","hi"});
    CHECK(ans.outputFile == "f.txt");
    CHECK(ans.appendMode == true);
    CHECK(ans.error.empty());
}

TEST_CASE("< sets inputFile") {
    std::vector<std::string> test = {"cat","<","f.txt"};
    ParsedCommand ans = parse(test);

    CHECK(ans.args == std::vector<std::string>{"cat"});
    CHECK(ans.inputFile == "f.txt");
    CHECK(ans.outputFile.empty());
    CHECK(ans.error.empty());
}

// ---- 2. empty ----

TEST_CASE("no tokens gives nothing and no error") {
    std::vector<std::string> test = {};
    ParsedCommand ans = parse(test);

    CHECK(ans.args.empty());
    CHECK(ans.outputFile.empty());
    CHECK(ans.inputFile.empty());
    CHECK(ans.error.empty());
}

// ---- 3. edges ----

TEST_CASE("> at the end with no file name is an error") {
    std::vector<std::string> test = {"echo","hi",">"};
    ParsedCommand ans = parse(test);

    CHECK_FALSE(ans.error.empty());
}

TEST_CASE("redirect can come before the command words") {
    // zsh allows this: "> f.txt echo hi" is the same as "echo hi > f.txt"
    std::vector<std::string> test = {">","f.txt","echo","hi"};
    ParsedCommand ans = parse(test);

    CHECK(ans.args == std::vector<std::string>{"echo","hi"});
    CHECK(ans.outputFile == "f.txt");
    CHECK(ans.error.empty());
}

// ---- 4. bad input ----

TEST_CASE("> followed by another > is an error") {
    // zsh says: parse error near `>'
    std::vector<std::string> test = {"echo","hi",">",">"};
    ParsedCommand ans = parse(test);

    CHECK_FALSE(ans.error.empty());
}

TEST_CASE("pipe links to the next command") {
    std::vector<std::string> test = {"ls","|","wc"};
    ParsedCommand ans = parse(test);

    CHECK(ans.error.empty());
    CHECK(ans.args == std::vector<std::string>{"ls"});
    REQUIRE(ans.next != nullptr);
    CHECK(ans.next->args == std::vector<std::string>{"wc"});
}

TEST_CASE("pipe with a missing side is an error") {
    CHECK_FALSE(parse({"|","cat"}).error.empty());
    CHECK_FALSE(parse({"echo","hi","|"}).error.empty());
}

TEST_CASE("&& || ; set op and next") {
    ParsedCommand ans = parse({"ls","&&","pwd"});
    CHECK(ans.op == Op::And);
    REQUIRE(ans.next != nullptr);
    CHECK(ans.next->args == std::vector<std::string>{"pwd"});

    CHECK(parse({"ls","||","pwd"}).op == Op::Or);
    CHECK(parse({"ls",";","pwd"}).op == Op::Semi);
    CHECK(parse({"ls"}).op == Op::None);
}

TEST_CASE("; at the end is fine but && and || are not") {
    CHECK(parse({"echo","hi",";"}).error.empty());
    CHECK_FALSE(parse({"echo","hi","&&"}).error.empty());
    CHECK_FALSE(parse({"echo","hi","||"}).error.empty());
}

TEST_CASE("> ; is an error") {
    // zsh says: parse error near `;'
    CHECK_FALSE(parse({"echo","hi",">",";"}).error.empty());
}

// ---- 5. combinations ----

TEST_CASE("pipe then &&") {
    ParsedCommand ans = parse({"ls","|","wc","&&","pwd"});

    CHECK(ans.op == Op::Pipe);
    REQUIRE(ans.next != nullptr);
    CHECK(ans.next->op == Op::And);
}

TEST_CASE("input and output redirection together") {
    std::vector<std::string> test = {"sort","<","in.txt",">","out.txt"};
    ParsedCommand ans = parse(test);

    CHECK(ans.args == std::vector<std::string>{"sort"});
    CHECK(ans.inputFile == "in.txt");
    CHECK(ans.outputFile == "out.txt");
    CHECK(ans.error.empty());
}

TEST_CASE("two output redirects, the last one wins") {
    // zsh/bash: "echo hi > a.txt > b.txt" writes to b.txt
    std::vector<std::string> test = {"echo","hi",">","a.txt",">","b.txt"};
    ParsedCommand ans = parse(test);

    CHECK(ans.outputFile == "b.txt");
}
