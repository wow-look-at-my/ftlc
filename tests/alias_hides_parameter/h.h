#pragma once
#include <vector>
template <class T> struct Volume {
	using Payload = T;
	T t{};
	Volume() = default;
	template <class V> Volume(const V& v) { build(v); }
	template <class V> void build(const V& v) { t = T(v.count()); }
};
template <class T, bool own> struct Traits {
	using Payload = typename T::Payload;
};
template <class T, class U, int d> struct Vec3 { T x; };
template <class O, class Leaf, class T, int d> struct Tree {
	using Payload = typename Traits<Leaf, true>::Payload;
	std::vector<Leaf> leaf{1};
	std::vector<int> find(int at, const Vec3<T, T, d>& p) const;
	std::vector<int> find(int at, const std::vector<T>& p) const;
	int size() const { return sizeof(Payload); }
};
