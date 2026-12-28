// Parameter packs that are both empty stay packs in a program of several units.
#pragma once
template <unsigned... I> struct Seq {};
template <unsigned N, unsigned... I> struct Make : Make<N - 1, N - 1, I...> {};
template <unsigned... I> struct Make<0, I...> { using Type = Seq<I...>; };
template <typename F, typename S> struct Parms;
template <typename R, typename... A, unsigned... I> struct Parms<R(A...), Seq<I...>> {
    template <typename... C> Parms(C&&...) {}
    int count() const { return sizeof...(A) * 10 + sizeof...(I); }
};
template <typename R, typename... P> struct Wrapper {
    template <typename D, unsigned... I> static int impl(const D& d, Seq<I...>, P... args) {
        using Tuple = Parms<R(P...), Seq<I...>>;
        Tuple t((P&&)args...);
        return d(t.count());
    }
    template <typename D> static int call(const D& d, P... args) { return impl(d, typename Make<sizeof...(P)>::Type{}, args...); }
};
