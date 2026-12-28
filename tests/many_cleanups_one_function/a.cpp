#include <cstdio>
// Each call can throw, and the cleanup of one local continues with that of the one before it. So the store to each local
// reaches the cleanup of all earlier ones. The number of locals times the number of joins must not cost memory.
int input, live;
int step(int k);
struct Held {
    int k;
    Held(int n) : k(step(n)) { ++live; }
    ~Held() { live -= k > -1; }
};
#define ONE(k) Held h##k(input + k); int v##k = step(h##k.k); if (v##k & 1) total += v##k; else total ^= step(v##k);
#define TEN(k) ONE(k##0) ONE(k##1) ONE(k##2) ONE(k##3) ONE(k##4) ONE(k##5) ONE(k##6) ONE(k##7) ONE(k##8) ONE(k##9)
#define HUNDRED(k) TEN(k##0) TEN(k##1) TEN(k##2) TEN(k##3) TEN(k##4) TEN(k##5) TEN(k##6) TEN(k##7) TEN(k##8) TEN(k##9)
#define THOUSAND(k) HUNDRED(k##0) HUNDRED(k##1) HUNDRED(k##2) HUNDRED(k##3) HUNDRED(k##4) \
    HUNDRED(k##5) HUNDRED(k##6) HUNDRED(k##7) HUNDRED(k##8) HUNDRED(k##9)
int all() {
    int total = 0;
    THOUSAND(1) THOUSAND(2)
    return total;
}
[[gnu::noinline]] int step(int k) {
    if (k == 2500) throw k;
    return k + 1;
}
int main(int argc, char **) {
    input = argc * 9000;
    std::printf("%d ", all());
    std::printf("%d ", live);
    input = argc;
    try {
        all();
    } catch (int k) {
        std::printf("%d ", k);
    }
    std::printf("%d\n", live);
}
