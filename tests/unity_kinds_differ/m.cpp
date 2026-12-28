extern "C" int printf(const char*, ...);
namespace sp { int a(); int b(); int outer(); }
int main() { int x = sp::a(), y = sp::b(); printf("%d %d %d\n", x, y, sp::outer()); }
