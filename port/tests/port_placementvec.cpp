#include "../src/moho/PlacementVectors.h"
#include "placementvec_fixture.h"

namespace placement {
using namespace Moho::draw;
struct Owner { U id; ~Owner() { Release(id); } };
struct Native {
    U kind;
    using Handle=std::shared_ptr<Owner>;
    Handle values[13]{};
    PlacementHandles<Owner> handles;
    PlacementTypes types;
    unsigned tokens[13]{};
    explicit Native(U k):kind(k) {
        if (k!=2) for (U j=1;j<13;++j) values[j].reset(new Owner{j});
    }
    const Moho::RUnitBlueprint* Token(U i) const {
        return i?reinterpret_cast<const Moho::RUnitBlueprint*>(&tokens[i]):nullptr;
    }
    const Handle& Value(U src) const { return src<13?values[src]:handles.items[src-13]; }
    void Reserve(U n) { handles.Reserve(n); }
    void Resize(U n,U src) { handles.Resize(n,Value(src)); }
    void Append(U src) { handles.Append(Value(src)); }
    void Insert(U at,U n,U src) {
        if (kind==2) InsertPlacementTypes(types,at,n,src<13?Token(src):types[src-13]);
        else handles.Insert(at,n,Value(src));
    }
    void Erase(U first,U last) {
        if (kind==2) ErasePlacementTypes(types,first,last);
        else handles.Erase(first,last);
    }
    void Trace(U n) const {
        if (kind==2) {
            Check(types.size()==n);
            std::printf(" %u:",U(types.capacity()));
            for (auto* p:types) {
                U id=0;
                while (id<13 && p!=Token(id)) ++id;
                Check(id<13);
                std::printf("%x",id);
            }
        } else {
            Check(handles.items.size()==n);
            std::printf(" %u:",U(handles.items.capacity()));
            for (auto& h:handles.items) std::printf("%x",h?h->id:0);
            for (auto& h:values) std::printf(".%x",U(h.use_count()));
        }
    }
    void Finish() {
        for (auto& h:values) h.reset();
        handles.Clear();
        types.clear();
    }
    static void Limits() {
        for (U i=0;i<3;++i) {
            try {
                PlacementHandles<Owner> handles;
                PlacementTypes types;
                if (!i) handles.Resize(0x20000000);
                else if (i==1) handles.Reserve(0x20000000);
                else InsertPlacementTypes(types,0,0x40000000,nullptr);
                std::abort();
            } catch (const std::length_error& e) { std::puts(e.what()); }
        }
    }
};
} // namespace placement
int main(int argc,char** argv) { return placement::Cases<placement::Native>(argc,argv); }