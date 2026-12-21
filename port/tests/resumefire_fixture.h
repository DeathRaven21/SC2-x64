#pragma once

namespace unitfire {
// The host retains the unit and the Lua methods. The weapon instance,
// userdata and its native pointer are serialized with the attacker.
inline constexpr char PrepareCheckpoint[]=R"lua(
local function name(x,key)
    __serialize_name_for_object[x]=key
    __serialize_object_for_name[key]=x
end
__serialize_name_for_object={}
__serialize_object_for_name={}
name(active.owner,'shooter')
name(active.OnCreate,'create')
name(active.OnFire,'fire')
name(active.OnGotTarget,'target')
name(getmetatable(active._c_object),'holder meta')
active.progress=37
active.alias=active
original=active
)lua";
inline constexpr char VerifyCheckpoint[]=R"lua(
assert(active~=original and active._c_object~=original._c_object)
assert(IsDestroyed(original) and not IsDestroyed(active))
assert(active.alias==active and active.progress==37)
assert(active.owner==original.owner and active.OnFire==original.OnFire)
assert(getmetatable(active._c_object)==getmetatable(original._c_object))
__serialize_name_for_object=nil
__serialize_object_for_name=nil
active=nil
original=nil
)lua";
} // namespace unitfire
