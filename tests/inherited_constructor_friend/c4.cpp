enum EConstEval { ConstEval };
struct Mem {};
template <int N, typename Base, typename Sub = void> class SzBase;
template <int N, typename Base, typename Sub> class SzBase {
public:
	class ForAny {
		template <int, typename, typename> friend class SzBase;
	public:
		[[gnu::nodebug]] constexpr ForAny() : Data(nullptr) {}
		[[gnu::nodebug]] explicit consteval ForAny(EConstEval) : Data(nullptr) {}
		void* Data;
	private:
		ForAny(const ForAny&);
		ForAny& operator=(const ForAny&);
	};
};
template <int N, typename Base> class Sz : public SzBase<N, Base, Sz<N, Base>> {
	using Super = SzBase<N, Base, Sz<N, Base>>;
public:
	class ForAny : public Super::ForAny {
		using Super::ForAny::ForAny;
	public:
		using Super::ForAny::Data;
		[[gnu::nodebug]] constexpr ForAny() = default;
	};
};
int main() { Sz<32, Mem>::ForAny x; return x.Data != nullptr; }
