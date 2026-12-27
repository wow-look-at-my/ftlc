#ifdef __cplusplus
extern "C" {
#endif
struct z_t { int a; };
enum mode { M_A, M_B = 5 };
typedef int (*cb)(struct z_t*, enum mode);
int api_run(struct z_t* z, enum mode m, cb f);
#ifdef __cplusplus
}
#endif
