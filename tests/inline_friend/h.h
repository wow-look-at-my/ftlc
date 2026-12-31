// The friend declaration says inline, so each unit can have the definition.
#pragma once
struct Handle {
    int k;
    inline friend unsigned key_of(const Handle& h);
};
#ifdef FIRST
int first_only();
#endif
unsigned key_of(const Handle& h) { return unsigned(h.k) * 3; }
