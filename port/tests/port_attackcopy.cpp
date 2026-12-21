#include "attackcopy_fixture.h"
#include "../src/moho/AiAttackerImpl.h"
#include "../src/moho/Entity.h"
#include "../src/moho/EntityPointerList.h"
#include <algorithm>
#include <cstring>

namespace attackcopy {
using namespace Moho;
template<class T> T* Pick(T* first,U j) { return j ? first+(j-1):nullptr; }
template<class T> void Show(const std::vector<T*>& v,T* first) {
    std::printf(" %u/%u ",U(v.size()),U(v.capacity()));
    for (auto* p:v) std::putchar('0'+int(p ? p-first+1:0));
}
struct Native {
    Entity entities[6];
    UnitWeapon weapons[6];
    CAcquireTargetTask tasks[6];
    void Entities(Sample s) {
        std::vector<Entity*> targets;
        for (U j=0;j<=s.Size();++j) AppendEntityPointer(targets,Pick(entities,s.Pick(j)));
        Show(targets,entities);
    }
    template<class T> void ListData(Sample s,T* objects) {
        std::vector<T*> src(s.Size());
        for (U i=0;i<s.Size();++i) src[i]=Pick(objects,s.Pick(i));
        struct Exit {};
        try {
            auto twin=src;
            Show(twin,objects);
            std::vector<T*> dest;
            dest.reserve(s.Capacity());
            dest.resize(s.Old());
            dest=src;
            auto* self=&dest;
            dest=*self;
            Show(dest,objects);
            T* copy[24]{};
            auto verify=[&] {
                Check(std::equal(src.begin(),src.end(),copy));
                std::fill_n(copy,s.Size(),objects);
            };
            Check(std::copy(src.begin(),src.end(),copy)==copy+s.Size());verify();
            if (!src.empty()) std::memmove(copy,src.data(),src.size()*sizeof(T*));
            verify();
            auto* p=twin.data();
            twin.swap(dest);
            Check(dest.data()==p && twin==src && dest==src);
            throw Exit{};
        } catch (const Exit&) {
            Check(src.size()==s.Size());
        }
    }
    void List(Sample s,bool task) {
        if (task) ListData(s,tasks);
        else ListData(s,weapons);
    }
    void Finish() {
        std::vector<Entity*> v;
        try { ReserveEntityPointers(v,0x40000000u); }
        catch (const std::length_error& e) {
            Check(!std::strcmp(e.what(),"vector<T> too long") && v.empty());return;
        }
        std::abort();
    }
};
} // namespace attackcopy

int main(int argc,char** argv) {
    return attackcopy::Cases<attackcopy::Native>(argc>1 ? std::atoi(argv[1]):512);
}
