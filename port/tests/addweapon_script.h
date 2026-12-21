#pragma once
namespace addweapon {
inline constexpr char setup[]=R"(
unit={}
result=''
local cls={}
cls.__index=cls
local function note(self,k)
  result=result..(self.owner==unit and self.key or '?')..k
end
function cls:OnCreate() note(self,'C') end
function cls:OnGotTarget() note(self,'G') end
function cls:OnFire() note(self,'F') end
function cls:OnLostTarget() note(self,'L') end
function cls:OnHaltFire() note(self,'H') end
function cls:OnDestroy() note(self,'D') end
function cls:OnEnableWeapon(b) note(self,b and 'E' or 'X') end
function unit:GetWeaponClass(key)
  return setmetatable({},{__call=function(_,owner)
    return setmetatable({key=key,owner=owner},cls)
  end})
end
)";
} // namespace addweapon
