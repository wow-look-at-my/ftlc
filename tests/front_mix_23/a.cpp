// a.cpp holds Lz.

#include <cstdio>
#include <vector>
#include <cstddef>
// a field with [[no_unique_address]] that is not a class, in a class laid out before its parts are complete
template <class T> struct Lz { T v; char c; };
struct Outer; struct Inner { [[no_unique_address]] int a[3]; [[no_unique_address]] char x; std::vector<Outer>* o; [[no_unique_address]] double* p; };
struct Outer { struct Part { Lz<Inner> l; [[no_unique_address]] long z; char y; }; Part p; [[no_unique_address]] Inner in; char last; };
template <class T> struct Rec { struct Nd { [[no_unique_address]] T t; [[no_unique_address]] Rec* r; char k; }; Nd n[2]; [[no_unique_address]] T q; };
struct Late { Rec<char> r; [[no_unique_address]] Rec<double>::Nd nd; char e; };
int main() { printf("%zu %zu %zu %zu %zu %zu\n", sizeof(Inner), sizeof(Outer), sizeof(Outer::Part), sizeof(Rec<char>), sizeof(Late), offsetof(Late, e)); }
