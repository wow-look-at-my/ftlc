#pragma once
// limits.h has another enumeration with this name. No unit reads both.
#include "moves.generated.h"
enum class Kind : unsigned char { Transform, Aim, Max };
struct Move {
	Kind kind;
	Move() : kind(Kind::Max) {}
	Move(int) : kind(Kind::Aim) {}
	bool same(const Move &o) const { return kind == o.kind && kind != Kind::Transform; }
};
template <class T>
T count() { return T(Kind::Max); }
template <Kind K>
int value() { return int(K); }
