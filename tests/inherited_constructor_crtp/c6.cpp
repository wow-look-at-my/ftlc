enum EConstEval { ConstEval };
struct Mem { static void Free(void*) {} };
template <int N, typename Sub> class SzBase {
public:
	using SizeType = int;
	class ForAny {
	public:
		constexpr ForAny() : Data(nullptr) {}
		explicit consteval ForAny(EConstEval) : Data(nullptr) {}
		void MoveToEmpty(typename Sub::ForAny& Other) { Data = Other.Data; Other.Data = nullptr; }
		~ForAny() { if (Data) static_cast<typename Sub::ForAny*>(this)->CallFree(Data); }
		void* Data;
	private:
		ForAny(const ForAny&);
		ForAny& operator=(const ForAny&);
	};
	template <typename E> class ForElement : public Sub::ForAny {
	public:
		E* Get() const { return (E*)this->Data; }
	};
};
template <int N, typename Base = Mem> class Sz : public SzBase<N, Sz<N, Base>> {
public:
	using Super = SzBase<N, Sz<N, Base>>;
	class ForAny : public Super::ForAny {
	public:
		using Super::ForAny::ForAny;
		using Super::ForAny::Data;
		constexpr ForAny() {}
		void CallFree(void* p) { Base::Free(p); }
	};
	template <typename E> class ForElement : public ForAny {
	public:
		ForElement() = default;
		explicit consteval ForElement(EConstEval) : ForAny(ConstEval) {}
		E* Get() const { return (E*)ForAny::Data; }
	};
};
int main() { Sz<32>::ForElement<int> x, y; x.MoveToEmpty(y); return x.Get() != nullptr; }
