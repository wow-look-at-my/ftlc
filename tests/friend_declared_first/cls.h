#pragma once
namespace N { class Man { friend void init(); friend int look(Man& m); static int v; int w = 3; }; }
class Top { friend void topInit(); friend int topGet(); static int v; };
