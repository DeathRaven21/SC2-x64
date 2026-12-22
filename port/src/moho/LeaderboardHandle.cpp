#include "LeaderboardHandle.h"
#include "gpg/ByteString.h"

namespace Moho {
LeaderboardInfo::LeaderboardInfo(const char* group,unsigned format,const char* suffix)
    : category(group),name(group),display(format) {
    name+='_';
    name+=suffix;
}

CLeaderboardHandle::~CLeaderboardHandle() {
    Listen(Download,0);
    Listen(Find,0);
}

void CLeaderboardHandle::Listen(Result kind,ID call) {
    auto& current=kind==Find?finding:downloading;
    if (current && service.listen) service.listen(*this,kind,current,false);
    current=call;
    if (current && service.listen) service.listen(*this,kind,current,true);
}

void CLeaderboardHandle::Request(const LeaderboardInfo& description) {
    if (description.name.empty()) return;
    info=description;
    ready=false;
    entry.score=0;
    entry.user=service.user?service.user():0;
    if (service.find)
        if (ID call=service.find(Name(),info.order,info.display)) Listen(Find,call);
}

void CLeaderboardHandle::Found(ID id,bool found) {
    OnFind(id,found,false);
}

void CLeaderboardHandle::Found(ID id,bool found,bool error,ID call) {
    if (call==finding) OnFind(id,found,error);
}

void CLeaderboardHandle::OnFind(ID id,bool found,bool error) {
    finding=0;
    if (ready || !found || error) return;
    if (service.name && info.name==service.name(id)) board=id;
    // The original requests the entries even when the name was different.
    Listen(Download,service.download?service.download(id,1,0,0):0);
}

void CLeaderboardHandle::Scores(ID data,int count) {
    OnScores(data,count);
}

void CLeaderboardHandle::Scores(ID data,int count,bool,ID call) {
    if (call==downloading) OnScores(data,count);
}

void CLeaderboardHandle::OnScores(ID data,int count) {
    downloading=0;
    if (ready) return;
    if (count>0 && service.read) service.read(data,0,entry);
    ready=true;
    auto use=[this](bool& written,const char* prefix) {
        if (written || !gpg::ByteString::StartsWithNoCase(Name(),prefix)) return false;
        written=true;
        Increment();
        return true;
    };
    if (use(service.bread,"BreadButtered")) return;
    if (use(service.patch,"Patch_1.25")) return;
    if (service.dlcAvailable && use(service.extra,"ExtraButter1")) return;
    if (!service.customName.empty()) use(service.custom,service.customName.c_str());
}

void CLeaderboardHandle::Write(int score) {
    if (service.log) service.log("Writing out "+info.name+" leaderboard");
    if (service.write) service.write(board,info.upload,score);
}

void CLeaderboardHandle::Increment() {
    Write(int(unsigned(entry.score)+1u));
}
} // namespace Moho
