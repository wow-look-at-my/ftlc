#pragma once
#include "base.h"
struct Derived : Base {
	Ref<Late> make() override;
};
