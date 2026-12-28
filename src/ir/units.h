
#pragma once
#include "front/ast.h"
#include "ir/ir.h"

// A batched link: child processes compile the units to files of compact IR, and the parent joins the files.
namespace Ftl::IR {

struct UnitWriteStats {
    u64 raw = 0, packed = 0;
};
// The IR and the facts of one batch of units. The call ends the use of the program.
String write_units(Program& prog, Module& mod, UnitWriteStats& stats);

struct MergeOptions {
    bool call_scan = false;
    // The place of each file in the link, for the messages.
    Vec<String> names;
};
struct MergeStats {
    usize functions = 0, bodies = 0, globals = 0, loaded = 0;
};
struct UndefinedSymbol {
    Function* fn = nullptr;
    String name, user;
};
struct Merged {
    Module mod;
    MergeStats stats;
    Vec<UndefinedSymbol> undefined;
    Vec<String> errors;
};
Merged merge_units(const Vec<String>& files, const MergeOptions& opts);

}
