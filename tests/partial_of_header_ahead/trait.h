#pragma once
extern "C" int printf(const char*, ...);
template <class T> struct Rank { static constexpr int value = 1; };
template <class T> struct Rank<T&> : Rank<T> {};
template <class T> struct Rank<T*> { static constexpr int value = 2; };
template <class T> struct Box { T v; };
template <class T> struct Rank<Box<T>> { static constexpr int value = 3; };
