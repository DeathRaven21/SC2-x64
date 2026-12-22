#include "SteamAchievements.h"
#include "AniLuaInternal.h"
#include "gpg/Log.h"
#include <utility>
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
struct Name { const char* key;const char* title; };
constexpr Name names[]={                                                       // 0x1521aa8
    {"ACH_STARTHERE","Start Here"},
    {"ACH_COMMUNICATIONBREAKDOWN","Communication Breakdown"},
    {"ACH_SECONDTARGET","Second Target"},
    {"ACH_DEEPFREEZE","Deep Freeze"},
    {"ACH_FATBOYPARADE","Fatboy Parade"},
    {"ACH_NUCLEARSTRIKE","Nuclear Strike"},
    {"ACH_RODGERSISRELIEVED","Rodgers is Relieved"},
    {"ACH_BARGEAHEAD","Barge Ahead"},
    {"ACH_ALARMING","Alarming"},
    {"ACH_PRISONBREAK","Prison Break"},
    {"ACH_HOLEINTHEGROUND","Hole in the Ground"},
    {"ACH_GORGED","Gorged"},
    {"ACH_REUNITED","Reunited"},
    {"ACH_DOWNLOADING","Downloading"},
    {"ACH_BUGSINTHESYSTEM","Bugs in the System"},
    {"ACH_ANIMALMAGNETISM","Animal Magnetism"},
    {"ACH_CLASSREUNION","Class Reunion"},
    {"ACH_WELLSTOCKED","Well Stocked"},
    {"ACH_TERRAFIRMA","Terra Firma"},
    {"ACH_EASYGOING","Easy Going"},
    {"ACH_AWINNERISYOU","A Winner is You"},
    {"ACH_SUPREMESTCOMMANDER","Supremest Commander"},
    {"ACH_KNOWSITALL","Knows it All"},
    {"ACH_COMPLETIST","Completist"},
    {"ACH_SCOREHOARDER","Score Hoarder"},
    {"ACH_SURVIVOR","Survivor"},
    {"ACH_BOTLORD","Bot Lord"},
    {"ACH_SURVIVALIST","Survivalist"},
    {"ACH_REPLAYER","Replayer"},
    {"ACH_CAKEWALK","Cakewalk"},
    {"ACH_GOODGAME","Good Game"},
    {"ACH_LUDDITE","Luddite"},
    {"ACH_TOTHEVICTOR","To the Victor..."},
    {"ACH_RUSHINFRONT","Rushin' Front"},
    {"ACH_SAMPLING","Sampling"},
    {"ACH_DATING","Dating"},
    {"ACH_COMMITTEDRELATIONSHIP","Committed Relationship"},
    {"ACH_SIGHTSEER","Sightseer"},
    {"ACH_SHARPSHOOTER","Sharp Shooter"},
    {"ACH_MASSTER","Masster"},
    {"ACH_MASTERBUILDER","Master Builder"},
    {"ACH_TIMECRUNCHER","Time Cruncher"},
    {"ACH_INTERNETCOMMANDER","Internet Commander"},
    {"ACH_FRIENDS","Friends"},
    {"ACH_RANKER","Ranker"},
    {"ACH_SUPREMEONLINECOMMANDER","Supreme Online Commander"},
    {"ACH_GOODFRIENDS","Good Friends"},
};
static_assert(sizeof(names)/sizeof(*names)==SteamAchievements::Count);

std::string Attribute(const SteamProfileServices& host,const char* key,const char* which,
                      std::size_t capacity) {
    const char* value=host.attribute?host.attribute(key,which):nullptr;
    if (!value) return {};
    std::size_t n=0;
    while (n<capacity && value[n]) ++n;
    return std::string(value,n);
}
}

SteamAchievements::SteamAchievements(SteamProfileServices host)
    :mHost(std::move(host)),mEntries{},
     mReceived(SteamProfileCallback::Received,mHost.watch,[this](const void* p,bool) {
         SteamStatsResult event(p);
         OnReceived(event.game,event.result);
     }),
     mStored(SteamProfileCallback::Stored,mHost.watch,[this](const void* p,bool) {
         SteamStatsResult event(p);
         OnStored(event.game,event.result);
     }),
     mAchievementStored(SteamProfileCallback::AchievementStored,mHost.watch,[this](const void* p,bool) {
         OnAchievementStored(SteamStatsResult(p).game);
     }) {
    mGame=mHost.appId?mHost.appId():0;
    for (unsigned i=0;i<Count;++i) {
        mEntries[i].key=names[i].key;
        mEntries[i].name=names[i].title;
    }
    Request();
}

bool SteamAchievements::Request() {
    // The achievement owner tests the two interfaces and the login state.
    // The stats owner's extra enabled check and reset are absent here.
    if (!mHost.CanRequest(false)) return false;
    auto user=mHost.currentUser();
    mReceived.Set(mHost.request(user));
    return true;
}

void SteamAchievements::OnReceived(Id game,int result) {
    if (game!=mGame) return;
    if (result!=1) {
        gpg::LOG_Printf("RequestStats - failed, %d\n",result);
        return;
    }
    gpg::LOG_Printf("Received stats and achievements from Steam\n");
    mReady=true;
    for (auto& e:mEntries) {
        if (mHost.readAchievement) mHost.readAchievement(e.key,e.achieved);
        e.name=Attribute(mHost,e.key,"name",128);
        e.description=Attribute(mHost,e.key,"desc",256);
    }
}

void SteamAchievements::Set(unsigned index) {
    if (index>=Count) return;
    const char* key=mEntries[index].key;
    if (!mReady) {
        gpg::LOG_Printf("SetAchievement: FAILURE:[%s]\n",key);
        return;
    }
    gpg::LOG_Printf("SetAchievement: SUCCESS:[%s]\n",key);
    if (mHost.setAchievement) mHost.setAchievement(key);
    if (mHost.store) mHost.store();
}

void SteamAchievements::OnStored(Id game,int result) {
    if (game!=mGame) return;
    if (result==1) gpg::LOG_Printf("Stored achievement for Steam\n");
    else gpg::LOG_Printf("AchievementsStored - failed, %d\n",result);
}

void SteamAchievements::OnAchievementStored(Id game) {
    if (game==mGame) gpg::LOG_Printf("Stored Achievement for Steam\n");
}

namespace {
int Empty(lua_State*) { return 0; }
int SetAchievement(lua_State* L) {
    auto& current=*static_cast<SteamAchievementBindings::Current*>(LuaBindingContext(L));
    double index=lua_tonumber(L,1);
    if (current && index>-1 && index<SteamAchievements::Count)
        if (auto* owner=current()) owner->Set(static_cast<unsigned>(index));
    return 0;
}
const LuaBinding display{"DisplayAchievementScreen",
    "DisplayAchievementScreen() - built in achievements screen",Empty};
const LuaBinding set{"SetOnlineAchievement",
    "SetOnlineAchievement(achievementId) - add to built in achievements",ani_lua::Invoke<SetAchievement>};
const LuaBinding save{"SaveOnlineAchievements",
    "SaveOnlineAchievements() - save to built in achievements",Empty};
}

SteamAchievementBindings::SteamAchievementBindings(LuaInitGroups& groups,Current current)
    :mCurrent(std::move(current)),
     mDisplay(groups.user,display,"<global>",nullptr,&mCurrent),
     mSet(groups.user,set,"<global>",nullptr,&mCurrent),
     mSave(groups.user,save,"<global>",nullptr,&mCurrent) {}
} // namespace Moho
