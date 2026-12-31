// The units declare one variable with different classes. The linker knows only its name.
typedef struct { unsigned short size; unsigned char magic[2]; } Head;
extern "C" const Head entry_point;
static const Head* found = nullptr;
int check() {
	found = &entry_point;
	return (found == &entry_point) * 1000 + found->size + found->magic[1];
}
