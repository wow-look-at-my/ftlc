#pragma once
#ifdef OTHER
inline int other_reading = 1;
#endif
namespace Space {
template <class T> struct Ball2 { static constexpr int size = sizeof(T); };
using Ball = Ball2<long>;
}
