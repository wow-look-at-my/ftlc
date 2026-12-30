extern "C" int printf(const char*, ...);
int a();
int b();
int main() { printf("%d %d\n", a(), b()); }
