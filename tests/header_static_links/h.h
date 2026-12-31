#pragma once
// Each unit has its own 'count', and 'to' of a unit points to the 'count' of that unit.
static int count = 1;
static int* const to = &count;
static int* const* const twice = &to;
int one();
int two();
int three();
