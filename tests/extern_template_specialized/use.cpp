#include "attr.h"
int direct(PictureAttr& a) { return a.write(1000) + a.read(3); }
int through_base(Base& b) { return b.write(2000) + b.read(4) + PictureAttr::kind(); }
