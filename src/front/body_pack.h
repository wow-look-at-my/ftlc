
#pragma once
#include "front/ast.h"

// The nodes of a function body take most of the memory that a unit adds. When other units follow, a finished body
// turns into a byte string of a few bytes per node. The unit gives the memory of its body arena back.
//
// A packed body unpacks by itself when the front end reads it. BodyView reads one without that.
namespace Ftl {

// While this lives, new nodes go to one arena.
class AstInto {
   public:
    explicit AstInto(AstArena& a) : old_(std::exchange(ast_at, body_packing ? &a : ast_at)) {}
    ~AstInto() { ast_at = old_; }
    AstInto(const AstInto&) = delete;
    AstInto& operator=(const AstInto&) = delete;

   private:
    AstArena* old_;
};

// The nodes that must outlive the unit, although a body holds them.
struct BodyKeep {
    Vec<const Expr*> exprs;
    Vec<const Stmt*> stmts;
};
// Before the first body. 'on' says that units follow: bodies are then packed, and equal types are one object.
void begin_bodies(bool on);
// Packs the bodies that the unit made, and frees the pages of the body arena that nothing in 'keep' needs. All nodes of
// the next unit go to that arena, except those of class definitions.
void pack_unit_bodies(const BodyKeep& keep);

// A body for one reader. The nodes of a packed body live as long as the view does. Threads can view one body at a time each.
class BodyView {
   public:
    explicit BodyView(const FuncBody& b);
    ~BodyView();
    BodyView(const BodyView&) = delete;
    BodyView& operator=(const BodyView&) = delete;
    [[nodiscard]] Stmt* get() const { return body_; }

   private:
    Stmt* body_;
    AstArena* own_ = nullptr;
};

}
