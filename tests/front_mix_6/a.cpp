#include <cstdio>
#include <utility>
// a member class template hides an alias template of the same name
template <class K, class V> struct TTup { K k; V v; };
template <class K, class V> using TPair = TTup<K, V>;
struct Info {
	template <typename T> struct TPair { T* a; T* b; TPair(T* a, T* b) : a(a), b(b) {} };
	typedef TPair<int  > FI;
	FI g;
	Info(int* a, int* b) : g(a, b) {}
};
// a member alias named like the member template of the base
struct Panel {
	template <class S> struct Scoped : S::Args {
		Panel* p;
		Scoped(Panel* p) : p(p) {}
		Scoped(Scoped&& o) : S::Args(std::move(o)), p(o.p) { o.p = nullptr; }
		~Scoped() { if (p) p->n += this->v; }
	};
	int n = 0;
};
struct HBox : Panel {
	struct Slot { struct Args { int v = 0; Args& operator[](int c) { v += c; return *this; } Args& Fill(int k) { v += 10 * k; return *this; } }; };
	using Scoped = Panel::Scoped<HBox::Slot>;
	Scoped Add() { return Scoped(this); }
};
struct VBox : HBox {
	struct Slot2 : HBox::Slot {};
	using Scoped = Panel::Scoped<VBox::Slot2>;
	Scoped Add() { return Scoped{this}; }
};
// explicit specialisation of a member class template declared before its primary body, inside a template
template <class E> struct Bit {
	template <E Mask, unsigned Size> struct Rep {
		template <unsigned S> struct It;
		template <> struct It<0u> { static constexpr E R = Mask; };
		template <unsigned S> struct It { static constexpr E R = (Mask << (S * Size)) | It<S - 1u>::R; };
		static constexpr unsigned N = (sizeof(E) * 8u / Size) - 1u;
		static constexpr E Result = It<N>::R;
	};
	static inline unsigned Ctz(E v);
};
template <> inline unsigned Bit<unsigned>::Ctz(unsigned v) { return __builtin_ctz(v); }
// the injected class name of an alias inside its own destructor call
template <class T> struct Bytes {
	using Nat = T;
	void kill() { Nat* p = (Nat*)this; p->Nat::~Nat(); }
	alignas(T) unsigned char pad[sizeof(T)];
};
struct D { ~D() { printf("~D\n"); } };
int main() {
	int a = 1, b = 2;
	Info i(&a, &b); printf("%d %d\n", *i.g.a, *i.g.b);
	HBox h; h.Add()[3]; h.Add().Fill(2)[4];
	{ HBox::Scoped s = h.Add(); s.Fill(1); }
	VBox v; v.Add()[7]; v.HBox::Add()[8];
	printf("%d %d\n", h.n, v.n);
	printf("%x %u\n", Bit<unsigned>::Rep<1, 4>::Result, Bit<unsigned>::Ctz(8));
	Bytes<D> d; d.kill();
}
