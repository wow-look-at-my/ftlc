// Some units make the constructors explicit. The class stays one class, and each unit keeps its own overload choice.
#ifndef STR_H
#define STR_H
#ifndef STR_EXPLICIT
#define STR_EXPLICIT
#endif
namespace lib {
class Str;
int size_of(const Str& s);
class Base { public: virtual ~Base() {} virtual int kind() const { return 1; } };
class Str : public Base {
public:
	STR_EXPLICIT Str(const char* s);
	STR_EXPLICIT inline Str(int n) : p("number"), extra(n) {}
	Str(const Str& o) = default;
	STR_EXPLICIT operator bool() const { return extra != 0; }
	int kind() const override;
	int n() const;
	static int made;
private:
	const char* p;
	int extra;
};
Str twice(const Str& s);
struct Pick {
	static int of(const Str&) { return 1; }
	static int of(...) { return 2; }
};
}
#endif
