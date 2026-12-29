// node.h holds Link.

#pragma once
// A macro changes the name of a member in one unit.
struct Link { void *user; int release; };
struct Node { int size; Link link; };
