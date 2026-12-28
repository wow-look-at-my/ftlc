#pragma once
// A static template belongs to its unit: the calls of another unit do not find it through their arguments.
struct Commands { int n = 0; };
template <class T> struct Array { T at; };
int first();
int second();
