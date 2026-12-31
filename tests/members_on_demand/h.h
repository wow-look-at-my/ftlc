#pragma once
extern "C" int printf(const char*, ...);

template <class A, class B> struct Same { static constexpr bool value = false; };
template <class A> struct Same<A, A> { static constexpr bool value = true; };

// Only a use of a member function can need the type of 'gone': the instance alone is valid.
template <class T>
struct Box {
	T v;
	explicit Box(T x) : v(x) {}

	T get() const { return v; }
	T get(int more) const { return v + T(more); }
	static int size() { return int(sizeof(T)); }
	template <class U> U as() const { return U(v); }
	template <class U> static typename U::type probe(const U*);
	template <class U> static void probe(...);
	using Probed = decltype(probe<T>(nullptr));
	static constexpr int rank() { return 7; }
	int late();
	int (*fn)(int) = nullptr;
	typename T::missing* gone(typename T::missing*);

   protected:
	int guarded() const noexcept { return 5; }

   private:
	int secret() const { return hidden(2); }
	int hidden(int k) const { return k * int(v); }

   public:
	int open() const { return secret() + guarded(); }
};
template <class T> int Box<T>::late() { return get(1) > get() ? 1 : 0; }

struct Num {
	struct missing {};
	using type = long;
	int n;
	operator int() const { return n; }
	Num(int k) : n(k) {}
};

template <class T>
struct Tall : Box<T> {
	using Box<T>::Box;
	using Box<T>::get;
	T get(char c) const { return T(c - 'a'); }
	int both() const { return this->guarded() + int(get('d')) + int(get(2)); }
};

template <class T> concept HasGone = requires(T& t) { t.gone(nullptr); };
template <class T> concept HasSecret = requires(T& t) { t.secret(); };
template <class T> concept HasNone = requires(T& t) { t.none(); };

template <class T>
struct Shape {
	virtual ~Shape() = default;
	virtual int area() const { return 1; }
	int twice() const { return 2 * area(); }
};
template <class T>
struct Square : Shape<T> {
	int area() const { return 9; }
};

int a();
int b();
