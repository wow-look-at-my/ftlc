int global(); int inner(); int late();
extern "C" int printf(const char*, ...);
int main() { printf("%d %d %d\n", global(), inner(), late()); }
