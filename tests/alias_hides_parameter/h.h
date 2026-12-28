#pragma once
template <class I, class T> struct Base { using Type = T; };
template <class T> struct Volume {
	using Payload = T;
	T t{};
	long pad = 0;
};
template <class O, class Leaf> struct Tree : Base<O, int> {
	using Payload = typename Leaf::Payload;
	int find(int at) const;
	int find(long at) const;
	template <class Q> int each(Q q) const;
	template <class Payload> int own(Payload q) const;
};
