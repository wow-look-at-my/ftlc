#define OWN_PICTURE
#include "attr.h"
template <> int PictureAttr::kind() { return 5; }
template <> int PictureAttr::write(int k) const { return value.w * value.h + k; }
template <> int PictureAttr::read(int k) { value = {k, k + 1}; return value.h; }
template struct Attr<Picture>;
