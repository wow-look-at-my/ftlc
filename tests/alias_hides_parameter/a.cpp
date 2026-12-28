#include "h.h"

template <class O, class Payload, class T, int d> std::vector<int> helper(const std::vector<int>& leaf, const Vec3<T, T, d>&) { return leaf; }
template <class O, class Payload, class T, int d> std::vector<int> helper(const Volume<Payload>&, const Vec3<T, T, d>&) { return {int(sizeof(Payload))}; }
template <class O, class Payload, class T, int d> std::vector<int> Tree<O, Payload, T, d>::find(int at, const Vec3<T, T, d>& p) const {
	if (at == 0) return helper<O, Payload, T, d>(leaf[at], p);
	return {};
}
template <class O, class Payload, class T, int d, class Q> std::vector<int> helper(const std::vector<int>& leaf, const Q&) { return leaf; }
template <class O, class Payload, class T, int d, class Q> std::vector<int> helper(const Volume<Payload>&, const Q&) { return {-int(sizeof(Payload))}; }
template <class O, class Leaf, class T, int d> std::vector<int> Tree<O, Leaf, T, d>::find(int at, const std::vector<T>& p) const {
	return helper<O, Payload, T, d>(leaf[at], p);
}
template struct Tree<int, Volume<char>, double, 3>;
template struct Tree<int, Volume<short>, double, 3>;
