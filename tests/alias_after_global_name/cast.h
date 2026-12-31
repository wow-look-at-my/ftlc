#pragma once
namespace Space {
namespace Inner {
template <class F> int cast(F f) { return f(static_cast<Ball*>(nullptr)); }
}
}
