#pragma once
namespace UE { namespace Math {
template <class T, class E = T> struct Box {
    T o;
    E r;
    bool operator==(const Box& b) const { return o == b.o; }
};
} }
using FBox = UE::Math::Box<double>;
struct Info {
    FBox b;
    int k;
};
inline bool operator<(const Info& a, const Info& b) { return a.k < b.k; }
// The anonymous namespace of a header is one namespace for all units.
namespace { inline int limit() { return 1; } }
int first();
int second();
