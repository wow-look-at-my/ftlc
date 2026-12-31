#pragma once
struct ui_st { int n; };
typedef struct ui_st UI;
inline int read_ui(const UI* u) { return u->n + int(sizeof(UI)); }
