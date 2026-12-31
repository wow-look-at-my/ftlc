#pragma once
template <class T> struct Set {
	T item{};
	Set() = default;
	void compact() { T other(item); }
};
template <class T> struct Map {
	Set<T> set;
	void compact() requires (&Set<T>::compact != nullptr) { set.compact(); }
	int size() const { return 3; }
};
