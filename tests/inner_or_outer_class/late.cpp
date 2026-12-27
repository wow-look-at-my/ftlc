#include "api.h"
#include "in.h"
int late() { ns::Node n; return n.get() * 1000 + ns::plain_size() * 10 + sizeof(ns::Plain); }
