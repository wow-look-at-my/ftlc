#include "h.h"

template struct Square<char>;
template <> int Box<Num>::size() { return 77; }

int b() {
	Tall<Num> t(Num(6));
	int cells[Box<Num>::rank()];
	int (Box<Num>::*late)() = &Box<Num>::late;
	Square<char> s;
	return t.both() * 1000 + t.as<int>() + int(sizeof cells / sizeof *cells) + (t.*late)() + Box<Num>::size() + s.twice();
}
