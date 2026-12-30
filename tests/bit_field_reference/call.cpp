struct Flags {
	unsigned used : 31 = 0, last : 1 = 0;
};

void reads(const unsigned&) {}
void writes(unsigned&) {}

int main() {
	Flags a;
	reads(a.used);
	writes(a.used);
}
