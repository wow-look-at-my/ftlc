#include <cstdio>
#include <cstring>
#include <cerrno>
#include <sys/socket.h>
#include <sys/stat.h>
#include <netinet/in.h>
#include <netinet/ip.h>
#include <netinet/ip_icmp.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <dlfcn.h>
#include <new>
#include <type_traits>
int main() {
	printf("%d %d %d %d %d\n", ETOOMANYREFS, EUSERS, EREMOTE, EDQUOT, ESTALE);
	printf("%d %d %d %d %d\n", EAI_NODATA, EAI_ADDRFAMILY, EAI_SYSTEM, SO_TIMESTAMP, SCM_TIMESTAMP);
	printf("%d\n", RTLD_DI_ORIGIN);
	int (*di)(void*, int, void*) = dlinfo; printf("%d\n", di != nullptr);
	in6_addr a; inet_pton(AF_INET6, "ff02::1", &a);
	const in6_addr* p = &a;
	printf("%d %d %d %d %d\n", !!IN6_IS_ADDR_MC_LINKLOCAL(p), !!IN6_IS_ADDR_MC_SITELOCAL(p), !!IN6_IS_ADDR_MC_NODELOCAL(&a), !!IN6_IS_ADDR_MC_GLOBAL(&a), !!IN6_IS_ADDR_MC_ORGLOCAL(&a));
	printf("%d %d %d %d %d\n", (int)sizeof(struct ip), (int)alignof(struct ip), (int)sizeof(struct icmp), ICMP_MINLEN, (int)sizeof(struct iphdr));
	alignas(struct icmp) unsigned char buf[64] = {};
	struct icmp* s = new (buf) struct icmp;
	s->icmp_type = ICMP_ECHO; s->icmp_code = 1; s->icmp_cksum = 0x203; s->icmp_id = 0x405; s->icmp_seq = 0x607; memcpy(s->icmp_data, "abc", 4);
	for (int i = 0; i < 12; ++i) printf("%x ", buf[i]);
	unsigned char ib[20]; memset(ib, 0, 20); struct ip* q = (struct ip*)ib; q->ip_v = 4; q->ip_hl = 5; q->ip_tos = 1; q->ip_len = 2; q->ip_id = 3; q->ip_off = 4; q->ip_ttl = 5; q->ip_p = 6; q->ip_sum = 7; q->ip_src.s_addr = 8; q->ip_dst.s_addr = 9;
	for (int i = 0; i < 20; ++i) printf("%x ", ib[i]);
	printf("%d %d %d %d\n", ICMP_ECHOREPLY, ICMP_DEST_UNREACH, ICMP_UNREACH, ICMP_TIME_EXCEEDED);
	auto lnk = [](const char* f) { struct stat st; if (lstat(f, &st) == -1) return false; return S_ISLNK(st.st_mode); };
	printf("%d %d %d\n", lnk("/proc/self/exe"), lnk("/nope"), (int)std::is_same_v<decltype(S_ISDIR(1)), bool>);
	static in6_addr nodes = { { { 0xff, 0x02, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1 } } };
	printf("%d %d\n", nodes.s6_addr[0], nodes.s6_addr[15]);
	a.s6_addr32[0] = 0x01020304; a.s6_addr16[7] = 0x0506; printf("%d %d\n", a.s6_addr[0], a.s6_addr[14]);
}
