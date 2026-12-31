/* In C terms the signature of count_up is that of the wrapper in b.cpp. */
enum level { LOW = 1, HIGH = 5 };
typedef int (*int_fn)(int *);
static int next(int *p) { return *p + 1; }
int_fn stepper = next;
typedef int (*level_fn)(enum level *);
static int count_up(enum level *l) { return (int)*l + 1; }
level_fn chosen = count_up;
int call_chosen(void) {
	enum level l = HIGH;
	int i = 9;
	return chosen(&l) + stepper(&i);
}
