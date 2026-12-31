static_assert(__COUNTER__ >= 0);
#include "join.h"
OWN_TYPE(__COUNTER__, 12)
#include "names.h"
#include "around.h"
#include "number.h"
#include "text.h"
#include "cond.h"
#include "spelled.h"
int c() {
    printf("%d %d %d %d %d\n", own_item(), in_names(), around, after, number);
    return printf("%s %d %d %d %d\n", text, digits, cond, made_11 * 10 + made_12, __COUNTER__);
}
