#include <cstdio>
struct Buffer {
	unsigned char head[4];
	unsigned short size;
	unsigned pad;
	unsigned long stamp;
	Buffer *volatile next;
	Buffer *link;
	unsigned char *volatile cursor;
};
extern thread_local Buffer *current;
struct Early {
	Early() { std::printf("%d %d\n", current != nullptr, current && current->cursor == (unsigned char *)current); }
} early;
int main() {}
