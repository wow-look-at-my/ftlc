#include "p.h"
namespace ue {
struct Node { int k; };
inline int hash(const Node& n) { return n.k * 1000; }
int hash(const P& p) { return p.v + hash(Node{3}); }
int hash(const Q& q) { return q.v + hash(P{}); }
int a() { return hash(Q{}); }
}
