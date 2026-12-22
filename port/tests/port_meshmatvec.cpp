#include "meshmatvec_fixture.h"
#include "MeshMaterialVector.h"

namespace meshmatvec {
using namespace Moho;
struct Native {
    MeshMaterialPtr values[Count];
    MeshMaterialSets sets;
    static void Setup() {
        Check(SimVectorAppendCapacity<8>(0x1ffffffe)==0x1fffffff);
        Check(SimVectorAppendCapacity<16>(0xffffffe)==0xfffffff);
        for (U i=0;i<2;++i) try {
            if (i) SimVectorAppendCapacity<8>(0x1fffffff);
            else SimVectorAppendCapacity<16>(0xfffffff);
            Check(false);
        } catch (const std::length_error& e) { Check(std::string(e.what())=="vector<T> too long"); }
    }
    static void Finish() {}
    Native() {
        for (U i=1;i<Count;++i) {
            values[i]=std::make_shared<MeshMaterial>();
            values[i]->firstIndex=i;
        }
    }
    ~Native() {
        sets.clear();
        for (U i=1;i<Count;++i) Check(values[i].use_count()==1);
    }
    void InsertSet(U index,int source) {
        if (source<0) InsertMeshMaterialSet(sets,index,{});
        else InsertMeshMaterialSet(sets,index,sets[source]);
    }
    U Size(U row) { return U(sets[row].size()); }
    void Insert(U row,U slot,int source,U value) {
        auto& set=sets[row];
        InsertMeshMaterial(set,slot,source<0?values[value]:set[source]);
    }
    void Assign(U source,U dest) { AssignMeshMaterialSet(sets[dest],sets[source]); }
    void Swap(U source,U dest) { sets[dest].swap(sets[source]); }
    void Copies(U i) {
        MeshMaterialSet temp=sets[i];
        Check(temp==sets[i]);
        AssignMeshMaterialSet(temp,{});
        Check(temp.empty());
    }
    void Trace() {
        Digest d;
        d.Add(U(sets.capacity()));
        for (auto& set:sets) {
            d.Add(U(set.size()));
            d.Add(U(set.capacity()));
            for (auto& p:set) d.Add(p?p->firstIndex:0);
        }
        for (auto& p:values) d.Add(U(p.use_count()));
        std::printf(" %08x",d.bits);
    }
};
} // namespace meshmatvec

int main(int argc,char** argv) { return meshmatvec::Run<meshmatvec::Native>(argc,argv); }
