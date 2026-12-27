#define STR_EXPLICIT explicit
#include "str.h"
#include <type_traits>
int from_user() {
	lib::Str s("b");
	const lib::Base& b = s;
	static_assert(!std::is_convertible<const char*, lib::Str>::value, "explicit");
	return lib::Pick::of("x") * 10 + lib::size_of(s) + lib::twice(lib::Str(5)).n() + b.kind();
}
