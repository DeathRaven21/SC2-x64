#pragma once
#include "freshproduction_fixture.h"

namespace scriptcaps {
using namespace freshproduction;
struct Trial : Plan {
    std::string create;
    // Keep command and toggle masks distinct. Query before edits, after them
    // and after restoring the blueprint so the source of each mask is visible.
    const char* steps[9]={
        "sample()",
        "actor:AddCommandCap(command) actor:AddCommandCap(command)",
        "actor:AddToggleCap(toggle) actor:AddToggleCap(toggle)",
        "sample()",
        "actor:RemoveCommandCap(command) actor:RemoveCommandCap('RULEUCC_Move')",
        "actor:RemoveToggleCap(toggle) actor:RemoveToggleCap('RULEUTC_WeaponToggle')",
        "actor:RestoreCommandCaps()",
        "actor:RestoreToggleCaps()",
        "sample()"
    };
    const char* controls[13]={
        "bit() actor:ToggleScriptBit(toggle) bit()",
        "actor:SetScriptBit(toggle,true) actor:SetScriptBit(toggle,true) bit()",
        "actor:SetScriptBit(toggle,false) bit()",
        "actor:AddToggleCap(toggle)",
        "actor:ToggleScriptBit(toggle) bit()",
        "actor:SetScriptBit(toggle,option) bit()",
        "actor:SetScriptBit(toggle,option) bit()",
        "actor:SetAutoMode(option)",
        "fire() actor:SetFireState(mode) fire()",
        "actor:SetFireState(mode) fire()",
        "actor:ToggleFireState() fire()",
        "actor:ToggleFireState() fire()",
        "actor:ToggleFireState() fire()"
    };
    const char* push="actor:AddWorldForce({(n-90)/19,(42-n)/17,99})";
    const char* shift="actor:AddWorldForce({1.125,-2.375})";
    explicit Trial(U i):Plan(i,false,nullptr) {
        records.insert(records.rfind("CommandCaps="),i%7
            ? "ToggleCaps={RULEUTC_WeaponToggle=true,RULEUTC_IntelToggle=true,RULEUTC_CloakToggle=true},"
            : "ToggleCaps={RULEUTC_ShieldToggle=true},");
        create="n="+std::to_string(i)+R"lua(
actor=CreateInitialArmyUnit(1,'tank')
assert(actor)
local commands={
    'RULEUCC_Move','RULEUCC_Stop','RULEUCC_Attack','RULEUCC_Guard',
    'RULEUCC_Patrol','RULEUCC_KillSelf','RULEUCC_RetaliateToggle','RULEUCC_Repair',
    'RULEUCC_Capture','RULEUCC_Transport','RULEUCC_CallTransport','RULEUCC_Nuke',
    'RULEUCC_EMP','RULEUCC_Teleport','RULEUCC_Ferry','RULEUCC_SiloBuildAntiNuke',
    'RULEUCC_SiloBuildRedirectNuke','RULEUCC_SiloBuildNuke','RULEUCC_SiloBuildEMP','RULEUCC_Sacrifice',
    'RULEUCC_Pause','RULEUCC_Dive','RULEUCC_Reclaim','RULEUCC_Dock',
    'RULEUCC_Jump','RULEUCC_Escort','RULEUCC_Resurrect','RULEUCC_OpenVendor',
    'RULEUCC_Script','RULEUCC_Ability','RULEUCC_FormAttack','RULEUCC_Invalid'
}
local toggles={
    'RULEUTC_ShieldToggle','RULEUTC_WeaponToggle','RULEUTC_JammingToggle','RULEUTC_IntelToggle',
    'RULEUTC_ProductionToggle','RULEUTC_StealthToggle','RULEUTC_GenericToggle','RULEUTC_SpecialToggle',
    'RULEUTC_CloakToggle'
}
command=commands[math.mod(n,32)+1]
toggle=toggles[math.mod(n,9)+1]
local options={true,false,nil,0,1,'false'}
option=options[math.mod(math.floor(n/9),6)+1]
local modes={'FIRESTATE_ReturnFire','FIRESTATE_HoldFire','FIRESTATE_HoldGround','FIRESTATE_Mix'}
mode=modes[math.mod(n,4)+1]
function actor:OnScriptBitSet(index) result=result..'+'..index end
function actor:OnScriptBitClear(index) result=result..'-'..index end
function bit()
    assert(type(actor:GetScriptBit(toggle))=='boolean')
    result=result..(actor:GetScriptBit(toggle) and 't' or 'f')
end
function fire() result=result..'/'..actor:GetFireState() end
function sample()
    for _,cap in commands do result=result..(actor:TestCommandCaps(cap) and 'Y' or '-') end
    for _,cap in toggles do result=result..(actor:TestToggleCaps(cap) and 'y' or '.') end
end
)lua";
    }
};
} // namespace scriptcaps
