#include "../src/moho/GroundDecalMaterials.h"
#include "groundmaterials_fixture.h"
#include <cstring>

namespace groundmesh {
using namespace Moho::draw;
struct Native : Trace {
    using Material=GroundDecalMaterial<U*,void*>;
    std::map<GroundDecalKey,Material> groups;
    U tags[33]{};
    std::shared_ptr<int> resource=std::make_shared<int>(5);
    U Size() const { return U(groups.size()); }
    void Compare(Key a,Key b) {
        auto pair=std::make_pair(a.diffuse,a.normal);
        Show(pair<std::make_pair(b.diffuse,b.normal));
    }
    void Values(const std::vector<U*>& items) {
        Show(U(items.size()));
        Show(U(items.capacity()));
        for (auto* p:items) Show(p?U(p-tags):0);
    }
    void Add(Key key,U serial) {
        Material m;
        m.sheets[0]={resource,nullptr};
        m.sheets[1]={resource,nullptr};
        m.ib={resource,nullptr};
        m.vb={resource,nullptr};
        m.indices=serial;
        m.vertices=serial*47;
        m.dirty=bool(serial&1);
        m.visible=bool(serial&2);
        for (U i=0;i<10;++i) {
            U j=(serial+7*i)%33;
            m.Insert((serial+i)%(i+1),j?tags+j:nullptr);
        }
        m.Insert(10,m.items[0]);
        m.Insert(3,m.items[8]);
        Values(m.items);
        std::vector<U*> copy=m.items;
        Values(copy);
        GroundDecalKey k{key.order,key.diffuse,key.normal};
        auto inserted=InsertGroundMaterial(groups,k,m);
        Show(inserted.second);
        Show(inserted.first->second.indices);
        Show(U(resource.use_count()));
    }
    void Lookup(Key key) {
        GroundDecalKey k{key.order,key.diffuse,key.normal};
        auto show=[&](auto it) { Show(it==groups.end()?~0u:it->second.indices); };
        show(groups.lower_bound(k));
        show(groups.find(k));
    }
    void Erase(U from,U to) {
        auto it=groups.erase(std::next(groups.begin(),from),std::next(groups.begin(),to));
        Show(it==groups.end()?~0u:it->second.indices);
    }
    void Snapshot() {
        Show(Size());
        Show(U(resource.use_count()));
        for (const auto& [key,m]:groups) {
            ShowKey({key.order,key.diffuse,key.normal});
            Show(m.indices);Show(m.vertices);
            Show(m.dirty);Show(m.visible);
            Values(m.items);
        }
        for (auto it=groups.rbegin();it!=groups.rend();++it) Show(it->second.indices);
    }
    void Finish() { groups.clear();Check(resource.use_count()==1); }
    static void Limits() {
        CheckGroundMaterialCount(0x35e50d5);
        try { CheckGroundMaterialCount(0x35e50d6);std::abort(); }
        catch (const std::length_error& e) { Check(!std::strcmp(e.what(),"map/set<T> too long")); }
        try { Moho::SimVectorAppendCapacity<4>(0x3fffffff);std::abort(); }
        catch (const std::length_error& e) { Check(!std::strcmp(e.what(),"vector<T> too long")); }
    }
};
} // namespace groundmesh
int main(int argc,char** argv) { return groundmesh::Cases<groundmesh::Native>(argc,argv); }
