#pragma once
#include "freshproduction_fixture.h"

namespace freshproduction {
constexpr const char* productView=R"lua(
tank={}
local ended,issued,queries=0,0,0
local mode,payload=nil,nil
local pressed,cleared=0,0
local context,controller=false,false
local saved,recalled=nil,false
local selecting,pointer=false,false
world={}
function startSelection() selecting=true end
function world:HandleEvent(e)
    assert(self==world and e.MouseX==51 and e.MouseY==66)
    if selecting then
        assert(e.Type=='ButtonPress' and e.KeyCode==1 and e.Modifiers.Left and e.Control==world)
        selecting,pointer=false,true
        return false
    end
    if controller then
        assert(e.JoystickButton=='X' and e.KeyCode==0)
        if pressed==2 then assert(e.Type=='JoystickButtonRelease')
        else assert(e.Type=='JoystickButtonPress') end
    elseif context then
        assert(e.KeyCode==3)
        if pressed==2 then assert(e.Type=='ButtonRelease')
        else assert(e.Type=='ButtonPress' and e.Modifiers.Right) end
    else assert(e.Type=='ButtonPress' and e.KeyCode==1 and e.Modifiers.Left) end
    assert(e.Control==world)
    pressed=pressed+1
    return e.Modifiers.Shift
end
function import(path)
    if path=='/lua/ui/uimain.lua' then
        return {StopCursorText=function() cleared=cleared+1 end}
    end
    if path=='/lua/ui/game/selection.lua' then
        return {
            ResetSelectionSets=function(groups)
                saved=groups
                assert(saved.release[1]==tank and not saved.release[2])
            end,
            ApplySelectionSet=function(name)
                assert(name=='release' and SelectUnits(saved[name])[1]==tank)
                recalled=true
            end
        }
    end
    assert(path=='/lua/ui/game/commandmode.lua')
    return {
        GetCommandMode=function()
            queries=queries+1
            return mode,payload
        end,
        EndCommandMode=function(clear)
            assert(clear==false and issued==0)
            ended=ended+1
        end,
        OnCommandIssued=function(order)
            assert(order.CommandType=='Move' or order.CommandType=='FormMove')
            assert(order.Units[1]==tank and not order.Units[2] and order.Clear)
            local p=order.Target.Position
            assert(order.Target.Type=='Position' and p and p[1]>0 and p[3]>0)
            issued=issued+1
        end,
    }
end
function pick(right,pad)
    context,controller=right,pad
    if saved then assert(recalled) elseif not pointer then assert(SelectUnits{tank}[1]==tank) end
    assert(GetSelectedUnits()[1]==tank)
    assert(ended==1)
    if not context then mode='order'; payload={name='RULEUCC_Move'} end
end
function check()
    assert(pressed==(context and 3 or 2) and cleared==(context and 2 or 1)+(pointer and 1 or 0))
    assert(queries==(pointer and 2 or 1) and issued==1)
end
)lua";

struct Click {
    float cursor[3]{};
    bool reverse=false,air=false,context=false,gamepad=false,grouped=false;
    bool pointer=false,box=false;
    U command=0;
    explicit Click(const Plan& d) {
        cursor[0]=d.goalX+(d.order%2 ? 8.f:-8.f);
        cursor[2]=d.goalZ+float(d.order%7);
        if (d.supplied) {
            cursor[0]=d.x+(d.order%2?7.f:-7.f);
            cursor[1]=d.map.hasWater?d.map.elevation:d.GroundHeight();
            cursor[2]=d.z+18.f;
        }
        air=d.air!=0;
        grouped=(d.order&1)!=0;
        pointer=(d.order&3)==2;
        box=(d.order&16)!=0;
        reverse=(d.order&2)!=0;
        context=(d.order&4)!=0;
        gamepad=context && (d.order&8)!=0;
        command=d.order+4096;
    }
    template<class Camera,class Position>
    static void Aim(Camera& camera,const Position& p) {
        camera.SetViewport({0,0},{800,600});
        camera.SetOrthographic(100,75,1,256);
        camera.SetLookAt({p.x,p.y+60,p.z},p,{0,0,-1});
    }
    const char* Setup() const {
        return gamepad?"pick(true,true)":context?"pick(true,false)":"pick(false,false)";
    }
    struct Feedback {
        bool gamepad;
        U cues=0;
        void Play(const char* name) {
            Verify(!std::strcmp(name,gamepad?"SC2/UI/Controller/snd_UI_controler_Mouse_Click_move":
                                               "SC2/SC2/Interface/HUD/snd_UI_HUD_Mouse_Click_move"));
            ++cues;
        }
        void Check() const {
            // Controller X release emits a second cue after the move dispatcher.
            Verify(cues==(gamepad?2u:1u));
            Show(0xc11c);
        }
    };
    void Check(bool queued,float x,float z) const {
        float dx=x-cursor[0],dz=z-cursor[2];
        Verify(queued && dx*dx+dz*dz<=(air?1.f:.25001f));
    }
};

// Give the synthetic factory's product a selectable UI category. Keep the
// shared two-blueprint production input identical for the other suites.
template<class T> void FollowProduct(const Plan& d,T issue) {
    if (d.supplied) return Test(d,Submit,issue);
    Plan match=d;
    const char* category="Categories={'LAND','MOBILE'";
    auto p=match.records.find(category);
    Verify(p!=std::string::npos);
    match.records.insert(p+std::strlen(category),",'SELECTABLE'");
    Test(match,Submit,issue);
}
} // namespace freshproduction
