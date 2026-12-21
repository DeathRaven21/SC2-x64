#pragma once
#include "worldidle_native.h"
#include "worldsnapshot_fixture.h"
#include "../src/moho/UserUnitLua.h"
#include "../src/moho/AniPose.h"

namespace worldselect {
struct Snapshot : Input {
    using Input::Input;
    LuaInitGroups groups;
    UserUnitLuaBindings forms{groups};
    std::shared_ptr<CAniPose> poses[2]{std::make_shared<CAniPose>(),std::make_shared<CAniPose>()};
    void Script(const char* source) { VerifyInput(!ui.Run(source,"@snapshot")); }
    void Begin(const SnapshotPlan&) {
        groups.user.Apply(ui.Get());
        auto prototype=UserUnitMethods().Get(ui.Get());
        for (U j=0;j<3;++j) {
            auto& u=units[j];
            u.InitializeQueues(db,*orders.rules);
            VerifyInput(u.Initialize(prototype));
            VerifyInput(u.Table().Push());
            lua_setglobal(ui.Get(),j==0?"a":j==1?"b":"c");
        }
        {
            UserUnit expired;
            VerifyInput(expired.Initialize(prototype));
            VerifyInput(expired.Table().Push());
            lua_setglobal(ui.Get(),"gone");
        }
        lua_settop(ui.Get(),0);
    }
    void Step(const SnapshotPlan& p,U frame,U j) {
        auto& u=units[j];
        SSTIUnitVariableData s;
        s.mUnknown00={p.Builder(j,frame)};
        for (U i=0;i<11;++i) s.mFlags68[i]=p.Flag(j,frame,i);
        for (U k=0;k<2;++k) if (p.Pose(j,frame,k)) s.mPoses[k]=poses[k];
        for (U k=0;k<3;++k)
            for (U i=0;i<p.Count(j,frame,k);++i) AppendUnitId(s.mLocalIds[k],{p.Id(j,frame,k,i)});
        u.Apply(orders,s,p.Flags(j,frame));
        Show(u.mFlags698);
        Show(u.mBuilder.Get()?u.mBuilder.Get()->mId.value:0u);
        Show(u.mFlag220);Show(u.mFlag221);
        for (U i:{2,4,9,10}) Show(u.mUnitVariable.mFlags68[i]);
        for (U k=0;k<2;++k) {
            Show(u.mPoses[k]==poses[k]);
            Show(poses[k].use_count()-1);
        }
        Show(Mask(orders.Selected()));
        for (auto* queue:{u.mQueue.get(),u.mAlternateQueue.get(),u.mFactoryQueue.get()}) {
            if (!queue) { Show(~0u);continue; }
            auto& entries=queue->Commands();
            Show(entries.size());
            for (auto& e:entries) Show(e.Get()?e.Get()->mConstant.mId:0u);
        }
    }
    void End() {
        Script("assert(not pcall(gone.GetSelectionSets,gone))");
        for (auto& pose:poses) VerifyInput(pose.use_count()==1);
        // The original failure path throws a C++ Lua error through its MSVC
        // frames. Exercise native unwinding and the already committed insert.
        Script("function import() return {AddUnitToSelectionSet=function() error('test selection') end} end");
        UserUnit source;
        source.AddSelectionSet("first");
        source.AddSelectionSet("second");
        bool threw=false;
        try { units[0].InheritSelectionSets(&source,ui.Get()); }
        catch (const LuaRuntimeError& e) { threw=std::string(e.what()).find("test selection")!=std::string::npos; }
        VerifyInput(threw && !lua_gettop(ui.Get()));
        VerifyInput(units[0].HasSelectionSet("first") && !units[0].HasSelectionSet("second"));
    }
};
} // namespace worldselect
