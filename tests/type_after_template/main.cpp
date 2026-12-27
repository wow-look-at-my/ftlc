struct SP { int a; };
namespace na { template <class T> struct SH { T t; int f() { return sizeof(SP); } }; }
namespace na { struct SP { char c[9]; }; }
int main() { return na::SH<char>().f(); }
