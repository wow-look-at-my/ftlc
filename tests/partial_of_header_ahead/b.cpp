#define CHECKED
#include "trait.h"
struct Local { int k; };
template <class T> int early(T&&) { return Rank<T>::value; }
template <class T> auto early_type(T&&) -> decltype(Rank<T>::value + 1L);
static_assert(sizeof(early_type(*(Box<Local>*)nullptr)) == sizeof(long) && Rank<const Box<Local>&>::value == 1);
static int before() { Box<Local> l{}; return early(l); }
#include "fixed.h"
int b() { Fixed<Local, 2> f{}; f.at(9).k = 7; return before() * 1000 + Rank<Fixed<Local, 2>>::value * 10 + f.v[1].k; }
