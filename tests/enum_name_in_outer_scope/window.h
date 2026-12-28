#pragma once
enum class Kind { Normal, Menu = 40 };
struct Win { Kind k = Kind::Menu; };
int use(const Win& w);
