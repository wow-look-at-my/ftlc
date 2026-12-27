#include "lex.h"
namespace UE { namespace Priv { struct S {}; template <class T> static void To(T) {} } void To(EApp e) { per += Lex(e); } }
namespace UE { namespace Priv { int run(S) { To(1); return per; } } }
int third() { UE::To(Yes); return per + UE::Priv::run({}); }
