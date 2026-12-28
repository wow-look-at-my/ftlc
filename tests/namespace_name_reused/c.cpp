struct UI { int k = 1; UI* next = nullptr; };
int c() { UI u; u.next = &u; return u.next->k + int(sizeof(UI)); }
