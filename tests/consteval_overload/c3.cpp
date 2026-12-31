template <class T> struct B {
	class ForAny {
	public:
		constexpr ForAny() : Data(nullptr) {}
		enum E { V };
		explicit consteval ForAny(E) : Data(nullptr) {}
		void* Data;
	};
};
int main() { B<int>::ForAny x; return x.Data != nullptr; }
