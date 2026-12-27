typedef struct { unsigned short size; unsigned char m1, m2; char pad[8]; int rest[4]; } Data;
extern "C" const Data entry_point = {32, 1, 7, {0}, {5, 6, 7, 8}};
int last() { return entry_point.rest[3] + (int)sizeof(entry_point); }
