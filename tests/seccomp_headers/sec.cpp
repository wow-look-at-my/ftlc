#include <linux/audit.h>
#include <linux/filter.h>
#include <linux/seccomp.h>
#include <sys/prctl.h>
#include <sys/socket.h>
#include <sys/syscall.h>
#include <linux/version.h>
#include <cstdio>
#include <cstddef>
int main() {
	sock_filter f[] = {BPF_STMT(BPF_RET + BPF_K, SECCOMP_RET_ALLOW)};
	sock_fprog p{1, f};
	printf("%zu %zu %d %x %zu\n", sizeof f, sizeof(seccomp_data), PR_SET_SECCOMP, AUDIT_ARCH_X86_64, offsetof(seccomp_data, args));
	return prctl(PR_SET_NO_NEW_PRIVS, 1, 0, 0, 0) || prctl(PR_SET_SECCOMP, SECCOMP_MODE_FILTER, &p);
}
