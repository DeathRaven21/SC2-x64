#include "dbcollections_fixture.h"
#include "blueprint_types.h"
#include "../src/moho/EntityDBCollections.h"
#include "../src/moho/IdPool.h"
#include "../src/moho/Unit.h"
#include "gpg/Archive.h"
#include <map>
#include <list>

namespace dbcollections {
using namespace Moho;
using namespace gpg;
using Pools=std::map<unsigned,IdPool>;
using List=std::list<Entity*>;
struct Native {
    Unit unit;
    Entity a,b;
    Entity* slots[4]{&a,&unit,nullptr,&b};
    RType *pools,*list;
    Native() {
        ENTITYDB_RegisterCollections();
        ENTITYDB_RegisterCollections();
        SER_RunHelpers();
        pools=bptest::Describe<Pools>();
        list=bptest::Describe<List>();
    }
    static auto File(FILE* f) { return std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f); }
    void Save(FILE* f,U i) {
        Data d{i};
        Pools m;
        for (U j=0;j<d.Groups();++j) {
            auto& pool=m[d.Key(j)];
            d.Fill(pool,j);
            IdPool copy(pool);
            auto ring=pool.mRecent;
            const auto& same=ring;
            ring=same;
            copy.mRecent=ring;
            Check(copy.mRecent.mHead==0);
            d.Probe(copy);
        }
        List l;
        for (U j=0;j<d.Count();++j) l.push_back(slots[d.Slot(j)]);
        bptest::Lexical(pools,&m);
        bptest::Lexical(list,&l);
        BinaryWriteArchive writer(File(f));
        for (Entity* e:slots) if (e) writer.PreRegisterOwned(REF_MakeDynamic(e));
        writer.Write(pools,&m,nullptr);
        writer.Write(list,&l,nullptr);
    }
    void Load(FILE* f,U i) {
        Data d{i};
        Pools m;
        m[1];
        List l{&a,&b};
        BinaryReadArchive reader(File(f));
        for (Entity* e:slots) if (e) reader.PreRegister(REF_MakeDynamic(e));
        reader.Read(pools,&m,nullptr);
        reader.Read(list,&l,nullptr);
        Check(m.size()==d.Groups() && l.size()==d.Count());
        U k=0;
        for (auto* e:l) Check(e==slots[d.Slot(k++)]);
        for (U j=0;j<d.Groups();++j) d.Probe(m.at(d.Key(j)));
    }
};
} // namespace dbcollections
int main(int argc,char** argv) {
    return entityser::Run<dbcollections::Native>(argc>1?std::atoi(argv[1]):512);
}
