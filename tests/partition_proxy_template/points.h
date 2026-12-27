// std::iter_swap calls a swap template of the proxy that operator* returns.
// This header has no guard on purpose.
#include <algorithm>
#include <cstddef>
#include <cstdio>
#include <iterator>
#include <vector>
namespace own {
template <class T> struct Ref {
	T* p;
	T n;
	Ref(T* q, T k) : p(q), n(k) {}
	Ref(const Ref& o) : p(o.p), n(o.n) {}
	const T& operator[](size_t i) const { return p[i]; }
	void swap(Ref& o) noexcept {
		for (T i = 0; i < n; ++i) std::swap(p[i], o.p[i]);
	}
	Ref& operator=(const Ref& o) {
		for (T i = 0; i < n; ++i) p[i] = o.p[i];
		return *this;
	}
};
template <class T> void swap(own::Ref<T>&& a, own::Ref<T>&& b) noexcept { a.swap(b); }
template <class T> void swap(own::Ref<T>& a, own::Ref<T>& b) noexcept { a.swap(b); }
template <class T> struct Points {
	std::vector<T> v;
	T dim;
	struct It {
		using iterator_category = std::random_access_iterator_tag;
		using value_type = size_t;
		using difference_type = size_t;
		using pointer = Points*;
		using reference = Points&;
		Points* own;
		size_t i;
		Ref<T> operator*() const { return Ref<T>(own->v.data() + i * own->dim, own->dim); }
		const It& operator++() { ++i; return *this; }
		const It& operator--() { --i; return *this; }
		It operator+(int32_t n) const { return It{own, i + n}; }
		It operator-(int32_t n) const { return It{own, i - n}; }
		size_t operator-(const It& o) const { return i - o.i; }
		bool operator==(const It& o) const { return i == o.i; }
		bool operator!=(const It& o) const { return i != o.i; }
		bool operator<(const It& o) const { return i < o.i; }
	};
	It begin() { return It{this, 0}; }
	It end() { return It{this, v.size() / dim}; }
};
struct Less {
	unsigned axis, limit;
	template <class P> bool operator()(const P& p) const { return p[axis] < limit; }
};
template <class T> struct Split {
	std::vector<T> base;
	template <class I> I run(I a, I b) { return std::partition(a, b, Less{0, base[0]}); }
};
}
