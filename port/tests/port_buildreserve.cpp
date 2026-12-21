#include "../src/moho/BuildReserve.h"
#include "../src/moho/CUnitCommand.h"
#include "../src/moho/Unit.h"
#include "blueprint_types.h"
#include "buildreserve_fixture.h"

namespace reserves {
using namespace Moho;
using namespace gpg;
static RType *map,*info;

struct Native {
    std::unique_ptr<Unit> units[slots];
    std::unique_ptr<CUnitCommand> commands[slots];
    BuildReserveMap cells;

    Native() {
        for (auto& u:units) u=std::make_unique<Unit>();
        for (auto& c:commands) c=std::make_unique<CUnitCommand>();
    }
    static void Init() {
        BUILD_RegisterReservations();
        SER_RunHelpers();
        info=bptest::Describe<SBuildReserveInfo>();
        map=bptest::Describe<BuildReserveMap>();
    }
    static void Finish() {}
    SBuildReserveInfo Make(Item v) {
        SBuildReserveInfo item;
        item.mUnit.Set(v.u<slots ? units[v.u].get():nullptr);
        item.mCommand.Set(v.c<slots ? commands[v.c].get():nullptr);
        return item;
    }
    void Insert(Item v) {
        auto item=Make(v);
        SBuildReserveInfo copy(item);
        auto* u=copy.mUnit.Get();
        auto* c=copy.mCommand.Get();
        Check(u==item.mUnit.Get() && c==item.mCommand.Get());
        if (u) Check(copy.mUnit.mNext==&item.mUnit);
        if (c) Check(copy.mCommand.mNext==&item.mCommand);
        auto* found=Unit::FromRef(REF_Make(u));
        Check(found==u && !Unit::FromRef(REF_Make(c)));
        Show(found!=nullptr);
        Show(cells.emplace(Vector2i{v.x,v.y},copy).second);
    }
    void Trace() {
        bptest::Lexical(map,&cells);
        std::vector<WeakLink*> us,cs;
        for (auto& [key,value]:cells) {
            Show(key.x);Show(key.y);
            auto index=[](auto& objects,auto* p) {
                if (!p) return slots;
                for (U i=0;i<slots;++i) if (objects[i].get()==p) return i;
                std::abort();
            };
            Show(index(units,value.mUnit.Get()));
            Show(index(commands,value.mCommand.Get()));
            us.push_back(&value.mUnit);
            cs.push_back(&value.mCommand);
        }
        auto next=[](WeakLink* p) { return p->mNext; };
        for (auto& u:units) Chain(u?static_cast<IUnit*>(u.get())->mWeakHead:nullptr,us,next);
        for (auto& c:commands) Chain(c?c->mWeakHead:nullptr,cs,next);
    }
    void Save(FILE* f,const std::vector<Item>* input) {
        BinaryWriteArchive w(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        for (auto& u:units) w.PreRegisterOwned(REF_MakeDynamic(u.get()));
        for (auto& c:commands) w.PreRegisterOwned(REF_MakeDynamic(c.get()));
        if (!input) return w.Write(map,&cells,nullptr);
        w.WriteUInt(unsigned(input->size()));
        for (auto& v:*input) {
            Vector2i key{v.x,v.y};
            auto item=Make(v);
            w.Write(RTYPE_Of<Vector2i>(),&key,nullptr);
            w.Write(info,&item,nullptr);
        }
    }
    void Load(FILE* f,bool raw) {
        BinaryReadArchive r(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        for (auto& u:units) r.PreRegister(REF_MakeDynamic(u.get()));
        for (auto& c:commands) r.PreRegister(REF_MakeDynamic(c.get()));
        if (raw) map->mSerLoad(&r,&cells,1,nullptr);
        else r.Read(map,&cells,nullptr);
    }
    void Erase(U seed) {
        U start=(seed*19)%(cells.size()+1);
        U count=(seed*7)%(cells.size()-start+1);
        auto it=std::next(cells.begin(),start);
        auto last=std::next(it,count);
        Check(cells.erase(it,last)==last);
    }
    void Expire(U u,U c) { units[u].reset();commands[c].reset(); }
};
} // namespace reserves
int main(int argc,char** argv) {
    return reserves::Cases<reserves::Native>(argc>1?std::atoi(argv[1]):256,"buildreserve64.tmp");
}
