#include "worldsnapshot_native.h"
#include "sessiongroups_fixture.h"
#include "../src/moho/SessionGroups.h"
#include "gpg/Archive.h"

namespace worldselect {
struct Session : Snapshot {
    using Snapshot::Snapshot;
    UserOrderLuaBindings orderForms{groups,orders};
    static void Check(const std::shared_ptr<SSessionSaveData>& saved,const SavedEntries& expected) {
        VerifyInput(saved && saved->mVersion2);
        const auto& sets=saved->mSelectionSets;
        VerifyInput(SavedEntries(sets.begin(),sets.end())==expected);
    }
    void Save(FILE* f,const SavedEntries& expected,U omit) {
        auto entries=orders.entities;
        UserEntity other;
        if (omit<3) entries[omit+12]=&other;
        auto saved=CaptureSessionGroups(entries);
        Check(saved,expected);
        gpg::BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        gpg::RRef owner{};
        WriteSessionSaveData(a,saved,&owner);
    }
    void Load(FILE* f,const SavedEntries& expected) {
        std::shared_ptr<SSessionSaveData> saved;
        {
            gpg::BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
            gpg::RRef owner{};
            ReadSessionSaveData(a,saved,&owner);
        }
        Check(saved,expected);
        auto observer=saved;
        auto* L=view.lua;
        view.lua=nullptr;
        RestoreSessionGroups(orders,saved);
        VerifyInput(saved && saved==observer && saved.use_count()==2);
        view.lua=L;
        RestoreSessionGroups(orders,saved);
        VerifyInput(!saved && observer.use_count()==1);
        Check(observer,expected);
        RestoreSessionGroups(orders,saved);
    }
};
} // namespace worldselect

int main(int argc,char** argv) {
    return RunIdle(argc,argv,worldselect::snapshotUnits,[](auto rules,unsigned n) {
        Moho::SESSION_RegisterSaveData();
        gpg::SER_RunHelpers();
        worldselect::RoundTrip<worldselect::Session>(rules,n,"sessiongroups64.tmp");
    });
}
