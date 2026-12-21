#include "worldview_native.h"

namespace worldselect {
struct Check : Native {
    using Native::Native;
    void Query() {
        auto input=orders.Selected();
        Show(Mask(input));
        Show(world.HasTeleportation(input));
        for (auto split:{&UserWorldView::SplitRally,&UserWorldView::SplitTransport,
                         &UserWorldView::SplitRebuilders,&UserWorldView::SplitFireState}) {
            UserSelection first,second;
            (world.*split)(input,first,second);
            Show(Mask(first));Show(Mask(second));
        }
        Show(world.CanMove());
        world.mCheckPath=true;
        Show(world.CanMove());
        auto prev=units[0].mUnitVariable.mPathMove;
        units[0].mUnitVariable.mPathMove=PMT_Invalid;
        Show(world.CanMove());
        view.cursor.x=23.5f;
        Show(world.CanMove());
        view.cursor.x=22.5f;
        units[0].mUnitVariable.mPathMove=prev;
        for (bool clear:{false,true}) {
            gpg::Vector3 pos{};
            Show(world.PatrolStart(input,pos,clear));Point(&pos.x);
        }
        gpg::Vector3 pos{};
        Show(world.FerryStart(input,pos));Point(&pos.x);
        for (U id=42;id<=46;++id) Show(world.CanJoinAttack(id));
        for (U i=0;i<4;++i) {
            auto* bp=commands[i]->mConstant.mBlueprint;
            for (float delta:{0.f,0.4f,2.5f}) {
                auto* hit=world.OrderAt(input,{32.5f+i+delta,-1,48.75f+i},*bp);
                Show(hit?hit->mConstant.mId:~0u);
            }
        }
        for (auto* cmd:commands) Show(world.CanPatrol(input,cmd));
        if (world.CanPatrol(input,commands[1])) world.ConvertToPatrol(input,*commands[1]);
        for (auto* cmd:commands) Show(cmd->Type());
        world.FilterConnected(input);
        Show(Mask(input));
    }
};
} // namespace worldselect
int main(int argc,char** argv) {
    bindtest::Entities host;
    bindtest::EntitiesSession catalog(worldselect::records);
    catalog.Publish();
    worldselect::Run<worldselect::Check>(catalog.rules.get(),argc>1?std::atoi(argv[1]):512);
}
