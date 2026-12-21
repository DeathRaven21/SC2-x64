/* Iterator identities shared by the SC2 base library and interpreter. */
#ifndef lkore_h
#define lkore_h

#include "lua.h"

LUAI_DATA char luaB_nextkey;
LUAI_FUNC int luaB_iterkind (lua_CFunction f);

#endif
