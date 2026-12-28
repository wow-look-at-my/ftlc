extern "C" int printf(const char*, ...);
int all(int k);
int b(int k);
int main() { printf("%d %d\n", all(5), b(2)); }
