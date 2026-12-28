#include "h.h"

template <class O, class Payload> int Tree<O, Payload>::find(int at) const { return at + int(sizeof(Payload)); }
template <class O, class Leaf> int Tree<O, Leaf>::find(long at) const { return int(at) + int(sizeof(Leaf)); }
template <class O, class Payload> template <class Q> int Tree<O, Payload>::each(Q) const { return int(sizeof(Payload) * 10 + sizeof(Q)); }
template <class O, class Leaf> template <class Payload> int Tree<O, Leaf>::own(Payload) const { return int(sizeof(Payload)); }
template struct Tree<int, Volume<char>>;
template struct Tree<int, Volume<short>>;
template int Tree<int, Volume<short>>::each(char) const;
template int Tree<int, Volume<short>>::own(double) const;
