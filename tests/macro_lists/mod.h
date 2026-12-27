#pragma once
#include "defs.h"
#include "core.h"
DECL_TRAIT(FName, 4)
struct FMod { FName N; uint32 F = LIMIT; int Get() const { return N.Id + F; } };
static FORCEINLINE int ModSize() { return LOCTEXT_LEN + sizeof(FMod); }
