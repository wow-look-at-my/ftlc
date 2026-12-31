#include "around.h"
#include "around.h"
OWN_TYPE(__COUNTER__, 10)
#include "number.h"
#include "text.h"
#include "cond.h"
#include "spelled.h"
int a() {
    printf("%d %d %d %d %d\n", own_item(), in_names(), around, after, number);
    return printf("%s %d %d %d %d\n", text, digits, cond, made_10 * 10 + made_11, __COUNTER__);
}
