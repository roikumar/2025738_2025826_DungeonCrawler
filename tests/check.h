#pragma once
// check.h: a tiny test helper shared by test_ds.cpp, test_world.cpp and test_game.cpp
// (we write our own instead of using a test library, so the project has no extra dependencies).
//
// How to use it:
//   CHECK(condition);      counts the check, and prints "FAIL file:line  condition" if it is false
//   REPORT("name");        prints "name: passed/total passed" and makes main() return
//                          0 when everything passed or 1 when any check failed
// DSA: none (test support code).
#include <iostream>

// Totals for the whole test program. "static" gives each .cpp file its own copy.
static int failures = 0, checks = 0;
// do { ... } while (0) makes the macro behave like one statement, so it is safe in if/else.
// __FILE__ and __LINE__ are filled in by the compiler; #c turns the condition into text.
#define CHECK(c) do { checks++; if (!(c)) { failures++; std::cout << "FAIL " << __FILE__ << ":" << __LINE__ << "  " #c "\n"; } } while (0)
#define REPORT(name) do { std::cout << name << ": " << checks - failures << "/" << checks << " passed\n"; return failures ? 1 : 0; } while (0)
