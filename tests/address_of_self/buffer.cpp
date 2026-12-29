struct Buffer {
	unsigned char head[4];
	unsigned short size;
	unsigned pad;
	unsigned long stamp;
	Buffer *volatile next;
	Buffer *link;
	unsigned char *volatile cursor;
};
static Buffer nothing = {{}, static_cast<unsigned short>(~0u), 0, 0, nullptr, nullptr, (unsigned char *)&nothing};
thread_local Buffer *current = &nothing;
