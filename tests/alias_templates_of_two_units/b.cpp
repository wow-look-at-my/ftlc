template <class T> using Cell = T[3];
template <class T> struct Trio { T a, b, c; };
template <class T> using Pair = Trio<T>;
template <class T> constexpr long weight = sizeof(T) * 7;
namespace { template <class T> using Hidden = const T&; }
using Word = long;
typedef struct { long k, l; } Plain;
enum { Limit = 20 };
int b() { Pair<int> p{3, 4, 5}; Hidden<int> h = p.c; Plain q{6, 7}; return int(sizeof(Cell<int>)) * 100 + h + int(weight<char>) * 1000 + int(sizeof(Word)) + int(q.l) * Limit + int(sizeof(p)); }
