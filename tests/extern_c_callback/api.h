extern "C" {
struct z_t { int a; };
enum mode { M_A, M_B = 5 };
typedef int (*cb)(z_t*, mode);
int api_run(z_t* z, mode m, cb f);
}
