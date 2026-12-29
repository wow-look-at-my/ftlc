// MIT License, see LICENSE
// Copyright (c) 2026 Rysana, Inc.

#pragma once
#include "front/ast.h"
#include "ir/ir.h"

namespace Ftl {
struct AbsentFacility;
}
namespace Ftl::IR {

struct UndefinedUse {
    Func* fn;
    Func* user;
    Function* irf;
};

// A program with more functions frees memory early, even where that costs time.
#ifndef FTLC_LARGE_PROGRAM
#define FTLC_LARGE_PROGRAM 100000
#endif
inline const usize large_program = [] {
    const char* v = std::getenv("FTLC_LARGE_PROGRAM");
    return v && *v ? usize(std::strtoull(v, nullptr, 10)) : usize{FTLC_LARGE_PROGRAM};
}();
// With this many functions left for the inliner, its copies have a budget: how much they can add to the code, in percent.
inline const usize copy_budget_program = 5 * large_program;
#ifndef FTLC_COPY_BUDGET
#define FTLC_COPY_BUDGET 10
#endif
struct LowerOptions {
    bool lifetime_marks = false;
    bool strict_aliasing = false;
    bool debug = false;
    bool debug_vars = false;
    bool call_scan = false;
    bool link = false;
    const Vec<String>* units = nullptr;
    UnorderedSet<const Func*>* reached = nullptr;
    Vec<UndefinedUse>* undefined = nullptr;
};

// What the report says about one undefined function. It needs nothing of the syntax tree.
struct UndefinedNote {
    String sig, best, best_at, user, via;
    StringView name;
    const AbsentFacility* absent = nullptr;
    SrcLoc at{}, use{};
    bool differs = false, header = false;
};
[[nodiscard]] Vec<UndefinedNote> describe_undefined(const Program& prog, const Vec<UndefinedUse>& undefined);
[[noreturn]] void report_undefined(const Vec<UndefinedNote>& undefined, const Vec<String>* units);

[[nodiscard]] Module lower(Program& prog, const LowerOptions& opts);

}
