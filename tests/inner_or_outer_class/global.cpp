#include "api.h"
class Node { public: int g = 40; };
namespace ns { int count(const Node* n, int more) { return n->g + more; } }
int global() { Node n; return ns::count(&n) * 100 + ns::plain_size() + ns::Hold<char>().size(); }
