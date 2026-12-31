template <class T>
struct IsKnown { static const bool value = false; };
enum class Kind : unsigned char;
template <>
struct IsKnown<Kind> { static const bool value = true; };
