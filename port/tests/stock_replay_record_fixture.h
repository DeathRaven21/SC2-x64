#pragma once
#include "stock_play_record.h"
#include "stock_replay_frontend.h"
#include "stock_save_session.h"

namespace stockrecord {
using namespace Moho;
using stockskirmish::Require;
using stockskirmish::Script;
using Title=stockreplay::detail::Title;

inline std::unique_ptr<SessionLaunch> Queue(Title& title,const char* aiSeat="p2_empty_bg") {
    auto& front=title.frontend;
    front.setupHost.startPreload=[](const auto&) {};
    front.setupHost.random=[](int n) { return n?1%n:0; };
    front.sessionHost.random=[] { return 123u; };
    front.sessionHost.ticks=[] { return std::int64_t(20); };
    front.services.elapsedTicks=[] { return 1234u; };
    Require(front.Initialize(),"recording title");
    auto& click=title.controls;
    click.Click(*front.main.menu,"rb_skirmish");
    click.Click(*front.main.menu,"rb_creategame");
    auto& setup=front.setup;
    Require(setup.active && setup.loaded && setup.menu,"recording skirmish setup");
    auto& maps=title.maps.Maps();
    auto row=std::find_if(maps.begin(),maps.end(),[](const auto& map) {
        return stockreplay::detail::Upper(map.id)=="SC2_MP_001";
    });
    Require(row!=maps.end() && setup.mapList.element,"MP001 map row");
    click.Click(*setup.menu,setup.mapList.element->name.c_str(),int(row-maps.begin()));
    Require(setup.map==&*row,"MP001 selection");
    click.Click(*setup.menu,aiSeat);
    Require(setup.playerList.element && setup.playerList.Count()>2,"AI choices");
    click.Click(*setup.menu,setup.playerList.element->name.c_str(),2);
    auto* manager=front.front.sessions->Current();
    Require(manager && manager->PlayerCount()==2,"AI seat");
    click.Click(*setup.menu,"btn_launch");
    for (int i=0;i<240 && !title.launches.Pending();++i) front.Update(1.f/60);
    auto queued=title.launches.Take();
    Require(queued && queued->mManager.get()==manager && queued->mInfo &&
            queued->mInfo->AsNew() && queued->mInfo->AsNew()->mRandomSeed==1234 &&
            queued->mInfo->mArmies.size()==2 && queued->mClients,"PC skirmish countdown");
    front.Shutdown();
    if (title.ui.stack.Find("tutorial_dialog")) title.ui.stack.Remove("tutorial_dialog");
    Require(title.display.scenes.empty() && !title.prefs.HasFile() && !lua_gettop(title.L),
            "private menu launch cleanup");
    return queued;
}

// Keep the title VM alive through the last decoder call, as in the player.
inline int Record(const char* data,const char* output,bool collision,
                  const std::function<void(Sim&,const SimFrame&)>& inspect) {
    std::unique_ptr<Title> title;
    std::unique_ptr<SessionLaunch> setup;
    {
        stockfiles::Mount files(data);
        title=std::make_unique<Title>();
        setup=Queue(*title);
    }
    using Recorder=stockplay::MatchRecording;
    auto* client=setup->mClients->LocalClient();
    std::printf("record menu %s record %u replay %u clients %u source %u\n",setup->mName.c_str(),
                unsigned(setup->mFlag24),unsigned(setup->mReplay),setup->mClients->ClientCount(),
                client?unsigned(client->mCommandSource):255u);
    Require(Recorder::Eligible(setup.get()) && !Recorder::Eligible(nullptr),"offline recording eligibility");
    setup->mFlag24=false;
    Require(!Recorder::Eligible(setup.get()),"disabled recording");
    setup->mFlag24=true;
    setup->mReplay=true;
    Require(!Recorder::Eligible(setup.get()),"nested replay recording");
    setup->mReplay=false;
    Recorder recording(setup.get(),output);
    auto play=[&](Sim& sim,freshproduction::LocalClient& local,stocksave::Session& slot) {
        stockworld::Session world(sim,local);
        Require(!slot.Loaded() && !sim.mTick && !local.beat,"fresh menu simulation");
        bool attached=recording.Attach(world);
        if (!attached && !collision) throw std::runtime_error(recording.LastError());
        Require(attached!=collision && recording.Recording()==attached &&
                world.launch.createReplay==attached && setup->mFlag24==attached,
                "recording startup and fallback");
        world.Prepare("factory={}",[&](const SimFrame& frame){ inspect(sim,frame); });
        Script(world.L,"assert(not SessionIsReplay() and not SessionIsMultiplayer() "
                       "and SessionGetLocalCommandSource()==1)");
        Script(world.L,attached?"assert(SessionIsBeingRecorded())":"assert(not SessionIsBeingRecorded())");
        Require(sim.mArmies.size()==2 && sim.mArmies[1]->GetBrain()->mSkirmish,
                "queued skirmish AI");
        auto* commander=world.receiver.FindUnit({0});
        Require(commander && commander->mQueue,"recorded commander");
        auto goal=commander->mPosition;
        goal.x+=6;
        SUnitCommand move(UNITCOMMAND_Move);
        move.mTarget={STITARGET_Position,{0xf0000000u},goal};
        world.orders.Issue(UserOrderContext::Units{commander},move,true,false);
        for (int i=0;i<90;++i) local.Advance();
        auto p=commander->mPosition;
        Require(local.beat==100 && sim.mTick==100 && std::hypot(p.x-goal.x,p.z-goal.z)<.5f &&
                recording.Beats()==(attached?100u:0u),"recorded command execution");
    };
    int result=stocksave::Run(true,play,data,nullptr,nullptr,nullptr,nullptr,{},setup.get());
    if (result) return result;
    if (collision) {
        Require(!recording.Finish() && !recording.LastError().empty(),"recording collision");
        return 0;
    }
    if (!recording.Finish()) throw std::runtime_error(recording.LastError());
    Require(recording.Finish() && !recording.Recording(),"recording finalization");
    const char* saved=output?"MenuCopy.SC2Replay":"Manual.SC2Replay";
    Require(recording.SaveCopy(saved) && !recording.SaveCopy(saved) &&
            !recording.SaveCopy("Taken.SC2Replay") && !recording.SaveCopy("../outside.SC2Replay"),
            "private Save Replay copy");
    LocalReplay parsed;
    Require(parsed.Open(saved) && parsed.header.mName==setup->mName &&
            parsed.header.mInfo->mRandomSeed==1234 && parsed.header.mInfo->mTeamInfo.size()==2 &&
            parsed.beats==100 && parsed.commands,"menu replay launch fields");
    std::printf("queued skirmish replay saved %s beats %u commands %u\n",saved,parsed.beats,parsed.commands);
    return 0;
}
} // namespace stockrecord
