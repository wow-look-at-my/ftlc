extern "C" int printf(const char*, ...);
int a(); int b(); int c();
int main() { printf("%d %d %d\n", a(), b(), c()); }
