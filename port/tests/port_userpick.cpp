#include "userpick_native.h"

namespace picktest {
// The old prop stays in the scene under fog while its ID is free for reuse.
// A visibility transition and receiver teardown must each release its links.
static void RetiredProps(bool reveal) {
    auto verify=[](bool condition) { if (!condition) std::abort(); };
    STIMap map{128,128};
    Case c{};
    c.items[2].p={64,4,64};
    c.items[2].w=.9238795f;
    c.items[2].y=.38268343f;
    Native session(c);
    auto& receiver=*session.receiver;
    auto& army=*receiver.Player().Army(0);
    auto grid=std::make_shared<CIntelGrid>(map,2);
    army.mConstant.mGrids[0]=grid;
    constexpr U id=ids[2];
    auto find=[&] { return receiver.Entries().at(id).object.get(); };
    ScopedWeakPtr<UserEntity> first(find());
    SimFrame killed;
    killed.mFocusArmy=0;killed.mFogOfWar=true;
    killed.mKilledProps.push_back({id});
    receiver.Apply(killed);
    verify(first.Get() && first.Get()->mHidden && !receiver.Entries().count(id));
    verify(!session.orders.entities.count(id));
    session.Pick(c.items[2].p,0,4);

    SimFrame reused;
    reused.mFocusArmy=0;reused.mFogOfWar=true;
    auto& info=reused.mNewEntities.emplace_back();
    info.mEntity={id};info.mBlueprint=session.bp[2].get();
    auto& update=reused.mUpdates.mEntities.emplace_back();
    update.mId=info.mEntity;
    update.mData.mTransform28=update.mData.mTransform44={{1,0,0,0},{48,4,48}};
    receiver.Apply(reused);
    ScopedWeakPtr<UserEntity> second(find());
    verify(first.Get() && first.Get()!=second.Get() && !second.Get()->mHidden);
    verify(receiver.Interpolate(*first.Get(),1).rotation.y!=0);
    session.Pick(c.items[2].p,0,4);
    if (reveal) {
        auto cell=IntelCellAt(c.items[2].p,grid->Step());
        grid->Cell(cell.x,cell.z)=1;
        SimFrame next;
        next.mFocusArmy=0;next.mFogOfWar=true;
        receiver.Apply(next);
        verify(!first.Get() && second.Get()==find());
        receiver.Apply(killed);
        verify(second.Get() && second.Get()->mHidden);
        next.mFogOfWar=false;
        receiver.Apply(next);
        verify(!second.Get());
    }
    session.receiver.reset();
    verify(!first.Get() && !second.Get());
}
} // namespace picktest

int main(int argc,char** argv) {
    picktest::RetiredProps(true);
    picktest::RetiredProps(false);
    return picktest::Run<picktest::Native>(argc,argv);
}
