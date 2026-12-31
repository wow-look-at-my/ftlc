template <class T> using Cell = T;
template <class T> struct Pack { T a, b; };
template <class T> using Pair = Pack<T>;
template <class T> constexpr int weight = sizeof(T);
namespace { template <class T> using Hidden = T*; }
using Word = short;
typedef struct { int k; } Plain;
enum { Limit = 10 };
int a() { Pair<Cell<int>> p{3, 4}; Hidden<int> h = &p.b; Plain q{5}; return int(sizeof(Cell<int>)) * 100 + *h + weight<char> * 1000 + int(sizeof(Word)) + q.k * Limit; }
