static_assert(__COUNTER__ >= 0);
static_assert(__COUNTER__ >= 0);
static_assert(__COUNTER__ >= 0);
#include "around.h"
#include "around.h"
OWN_TYPE(__COUNTER__, 11)
#include "number.h"
#include "text.h"
#include "cond.h"
#include "spelled.h"
int b() {
    printf("%d %d %d %d %d\n", own_item(), in_names(), around, after, number);
    return printf("%s %d %d %d %d\n", text, digits, cond, made_13 * 10 + made_14, __COUNTER__);
}
