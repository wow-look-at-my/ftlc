#include "attr.h"
int direct(PictureAttr& a);
int through_base(Base& b);
struct Wide : PictureAttr { using PictureAttr::Attr; int write(int k) const override { return k - PictureAttr::write(0); } };
int main() {
	PictureAttr a(Picture{6, 7});
	Attr<int> i(8);
	Wide w(Picture{2, 5});
	int x = direct(a), y = through_base(a), z = direct(w);
	printf("%d %d %d %d\n", x, y, z, through_base(w) + i.write(1) + i.read(2));
}
