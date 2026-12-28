#pragma once

template <class T>
struct List {
	T head;
};
template <class T>
static char (&is_list(const List<T>*))[2];
static char (&is_list(...))[1];
template <class T>
constexpr bool IsList = sizeof(is_list(static_cast<T*>(nullptr))) == 2;

static int own(int n);
inline int twice(int n) { return 2 * n; }
