#if !__has_builtin(__builtin_readcyclecounter)
#error no cycle counter
#endif
int main() { unsigned long long a = __builtin_readcyclecounter(), b = __builtin_readcyclecounter(); return b <= a; }
