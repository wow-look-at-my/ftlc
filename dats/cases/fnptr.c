#include <pthread.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

static int twice(int x) { return 2 * x; }
static int thrice(int x) { return 3 * x; }
static void* worker(void* arg) { return (void*)(intptr_t)twice((int)(intptr_t)arg); }
static void handler(int sig, siginfo_t* si, void* ctx) { (void)si; (void)ctx; (void)!write(1, "sigaction handler ran\n", 22); }
static void at_exit_fn(void) { puts("atexit ran"); }

int main(void) {
	int (*f)(int) = twice;
	uintptr_t as_int = (uintptr_t)f;
	int (*back)(int) = (int (*)(int))as_int;
	void* as_void = (void*)thrice;
	int (*back2)(int) = (int (*)(int))as_void;
	printf("roundtrip: %d %d\n", back(21), back2(5));
	printf("fn pointer looks like a code address: %s\n", as_int > 0x10000 ? "yes" : "no (small number)");
	printf("distinct: %d, stable: %d\n", (void*)twice != (void*)thrice, f == twice);
	unsigned char first;
	if (as_int > 0x10000) { memcpy(&first, (void*)as_int, 1); printf("can read code byte\n"); }
	pthread_t t;
	void* ret;
	pthread_create(&t, NULL, worker, (void*)(intptr_t)8);
	pthread_join(t, &ret);
	printf("thread: %d\n", (int)(intptr_t)ret);
	struct sigaction sa = {0};
	sa.sa_sigaction = handler;
	sa.sa_flags = SA_SIGINFO;
	sigaction(SIGUSR2, &sa, NULL);
	raise(SIGUSR2);
	atexit(at_exit_fn);
	unsigned char code[] = {0x8d, 0x04, 0x7f, 0xc3};
	void* mem = mmap(NULL, 4096, PROT_READ | PROT_WRITE | PROT_EXEC, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
	memcpy(mem, code, sizeof code);
	int (*jit)(int) = (int (*)(int))mem;
	printf("jit: %d\n", jit(14));
	fflush(stdout);
	return 0;
}
