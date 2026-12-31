#pragma once
extern "C" int printf(const char*, ...);
namespace UE { namespace Math {
template <class T> struct TQ { T v; };
template <class T> struct TM { T a; TQ<T> ToQuat() const; int n() const { return int(a); } };
} }
using FQ4f = UE::Math::TQ<float>; using FQ4d = UE::Math::TQ<double>;
using FM4f = UE::Math::TM<float>; using FM4d = UE::Math::TM<double>;
template <> FQ4f FM4f::ToQuat() const;
template <> FQ4d FM4d::ToQuat() const;
static int per_unit = MODE;
