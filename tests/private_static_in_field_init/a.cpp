#include <type_traits>
class H1 { static constexpr unsigned long IV = 0; struct { unsigned long s = IV; } f; public: int k; }; static_assert(std::is_default_constructible_v<H1>, "1");
class H2 { static constexpr unsigned long IV = 0; static constexpr unsigned SB = 5; struct { unsigned long s : SB = 0; unsigned long t : 3 = 1; } f; public: int k; }; static_assert(std::is_default_constructible_v<H2>, "2");
class H3 { static constexpr unsigned long IV = 0; struct N { unsigned long s : 3 = IV; } f; public: int k; }; static_assert(std::is_default_constructible_v<H3>, "3");
class H4 { static constexpr unsigned long IV = 0; unsigned long s = IV; }; static_assert(std::is_default_constructible_v<H4>, "4");
class H5 { static constexpr unsigned long IV = 0; struct N { unsigned long s = IV; } f; }; static_assert(std::is_default_constructible_v<H5>, "5");
class H6 { static constexpr unsigned long IV = 0; struct N { unsigned long s = IV; N() {} } f; }; static_assert(std::is_default_constructible_v<H6>, "6");
int main() {}
