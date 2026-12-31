// Unreal prepares the fields of an object, and then a placement new runs a constructor that leaves them alone.
#include <cstdio>
#include <cstring>
#include <new>
#include <vector>
#include <string>
#include <memory>
enum ENoInit { NoInit };
enum EInternal { EC };
template <class T> struct Ptr {
	T *p;
	Ptr(ENoInit) {}
	Ptr(T *q) : p(q) {}
};
struct Name {
	int a, b;
	Name(ENoInit) {}
	Name(int x) : a(x), b(x) {}
};
struct Base {
	int flags, index;
	Ptr<int> cls;
	Name name;
	Ptr<Base> outer;
	Base() : cls(NoInit), name(NoInit), outer(NoInit) {}
	Base(int *c, int f, int n) : flags(f), index(f), cls(c), name(n), outer(this) {}
	virtual ~Base() {}
	void *operator new(size_t, EInternal *p) { return p; }
	void *operator new(size_t, void *p) { return p; }
	void operator delete(void *) {}
};
struct Object : Base { Object() {} Object(const int &x) {} };
struct Implicit : Object { int m = 3; virtual int f() { return 1; } };
struct Defaulted : Object { Defaulted() = default; int m; };
struct User : Object { User(); int m[4]; };
User::User() : m{} {}
struct Taking : Object { Taking(const int &x) : Object(x) {} };
struct Zeros : Object { int a[40] = {}; bool b = false; };
struct Plain : Object {};
struct Deep : Zeros { Deep() = default; Ptr<int> q{nullptr}; };
struct Second { virtual void g() {} int z = 0; };
struct Two : Object, Second { int k = 0; };
struct Inherit : Taking { using Taking::Taking; int y = 0; };
struct Vec : Object { Vec(const int &x) : Object(x) {} std::vector<int> v = {1}; int z; };
struct Vec2 : Object { Vec2(const int &x) : Object(x) {} std::vector<int> v; };
struct Vec3 : Object { std::vector<int> v; };
struct Vec4 : Object { std::vector<int> v = {1, 2}; };
struct Str : Object { std::string s = "x"; };
struct Uni : Object { std::unique_ptr<int> s; };
struct Leaf : Vec3 { int q; };
struct Leaf2 : Vec { Leaf2(const int &x) : Vec(x) {} int q; };
struct Leaf3 : Str { Leaf3(const int &x) {} std::vector<int> w; };
struct Big : Vec4 { Big(const int &x); int room[100]; std::string s; };
Big::Big(const int &x) : s("a") {}
int cls;
template <class T> void *alloc() {
	alignas(16) static char room[sizeof(T)];
	std::memset(room, 0, sizeof room);
	new ((void *)room) Base(&cls, 5, 7);
	return room;
}
template <class T> void check(const char *n, void (*make)(void *)) {
	void *p = alloc<T>();
	make(p);
	T *t = (T *)p;
	std::printf("%s %d %d %d %d\n", n, t->flags, t->cls.p == &cls, t->name.a, t->outer.p == (Base *)p);
}
#define C(T) check<T>(#T, [](void *p) { new ((EInternal *)p) T; })
#define X(T) check<T>(#T, [](void *p) { int x = 1; new ((EInternal *)p) T(x); })
#define E(T) check<T>(#T "()", [](void *p) { new ((EInternal *)p) T(); })
int main() {
	C(Object); C(Implicit); C(Defaulted); C(User); C(Zeros); C(Plain); C(Deep); C(Two);
	X(Object); X(Taking); X(Inherit);
	C(Leaf); X(Leaf2); X(Leaf3); X(Big); X(Vec); X(Vec2); C(Vec3); C(Vec4); C(Str); C(Uni);
}
