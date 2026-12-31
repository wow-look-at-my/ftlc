#pragma once
// The pointers of f.cpp have other types than the functions of a.cpp: each call must still reach its function.
typedef void (*any_fn)();
any_fn pick(int k);
