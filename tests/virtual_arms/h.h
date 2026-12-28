#pragma once
// Most classes inherit a virtual function. The classes that reach one function in the same way share a call.
struct Root {
    virtual ~Root() {}
    virtual int id() const { return 1; }
    virtual int twice() const = 0;
    virtual Root *self() { return this; }
};
struct Side {
    int pad = 7;
    virtual int side() const { return pad; }
};
struct A : Root { int twice() const override { return id() * 2; } };
struct B : A { int id() const override { return 3; } };
struct C : B {};
struct D : B { D *self() override { return this; } int extra = 9; };
// Side is not the first base: the call moves the pointer.
struct E : A, Side { int side() const override { return pad + 1; } };
struct F : E {};
struct G : Side, B { int id() const override { return pad * 10; } };
// Root is a virtual base: the path to it depends on the class.
struct V { virtual int v() const { return 100; } int n = 5; };
struct V1 : virtual V { int v() const override { return n + 1; } };
struct V2 : virtual V { int m = 6; };
struct V3 : V1, V2 { int k = 8; };
struct V4 : V3 { int v() const override { return n + m + k; } };
Root *make(int k);
Side *make_side(int k);
V *make_v(int k);
