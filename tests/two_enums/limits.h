#pragma once
enum class Kind : unsigned char { Free, Limit, Locked };
struct Limits {
	Kind kind = Kind::Limit;
	int number() const { return int(kind) + 10 * int(Kind::Locked); }
};
