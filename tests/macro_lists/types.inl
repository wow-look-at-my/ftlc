#ifdef TYPE_LIST
#undef TYPE_LIST
#endif
#define TYPE_LIST(X) X(Foo) X(Bar)
enum EType {
#define ITEM(n) Type_##n,
TYPE_LIST(ITEM)
#undef ITEM
Type_Max };
