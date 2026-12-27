enum class EF : unsigned { A = 1 };
constexpr unsigned a(EF e) { return (__underlying_type(EF))e; }
int main() { return a(EF::A); }
