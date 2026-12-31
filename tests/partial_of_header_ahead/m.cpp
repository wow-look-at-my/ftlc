extern "C" int printf(const char*, ...);
int a();
int b();
int main() { int x = a(), y = b(); printf("%d %d\n", x, y); }
