#include "in.h"
#include "api.h"
namespace ns { int Node::get() const { return v; } int count(const Node* n, int more) { return n->get() + more + int(Kind::A); } }
int inner() { ns::Node n; return ns::count(&n) * 100 + ns::plain_size() + ns::Hold<short>().size(); }
