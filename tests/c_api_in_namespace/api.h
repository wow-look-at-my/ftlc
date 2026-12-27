#ifndef API_H
#define API_H
#ifdef __cplusplus
extern "C" {
#endif
typedef struct z_s { int a; struct state* st; } z_t;
typedef enum { M_A, M_B = 5 } mode;
typedef int (*cb)(z_t*, mode);
int api_run(z_t* z, mode m, cb f);
extern const int api_tab[4];
static inline int api_inl(z_t* z) { return z->a * MUL; }
#ifdef __cplusplus
}
#endif
#endif
