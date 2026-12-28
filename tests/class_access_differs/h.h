#pragma once
extern "C" int printf(const char*, ...);
#ifdef OWNER
#define PACKAGE_SCOPE public
#else
#define PACKAGE_SCOPE protected
#endif
template <class T> struct Map { T t; T* find() { return &t; } Map() : t(3) {} };
template <class T> struct Lazy;
class Reg {
public:
	static Reg& get();
	int name(int k) const;
	virtual int v() { return 1; }
	virtual ~Reg();
private:
	template <class I> struct Pri {
		int n;
		Pri(int k) : n(k + sizeof(I)) {}
		virtual ~Pri() = default;
	};
	typedef Pri<int> IntPri;
	Map<IntPri> m;
	friend struct Lazy<Reg>;
PACKAGE_SCOPE:
	Reg();
};
inline int inl() { return Reg::get().name(2); }
