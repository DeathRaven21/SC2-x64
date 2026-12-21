#include "orderpointers_fixture.h"
#include "../src/moho/SimOrderLua.h"
#include "../src/moho/CUnitCommand.h"
#include <stdexcept>

namespace orderpointers {
using namespace Moho;
struct Native {
    CUnitCommand values[slots];
    std::vector<CUnitCommand*> list;
    static void Errors() {
        std::vector<CUnitCommand*> v;
        try { v.reserve(v.max_size()+1);std::abort(); }
        catch (const std::length_error&) {}
    }
    void Insert(U at,U index,bool) {
        auto* command=index<slots?values+index:nullptr;
        InsertCoordinatedCommand(list,at,index>slots?list[index-slots-1]:command);
    }
    void Trace() {
        std::printf(" %u/%u",U(list.size()),U(list.capacity()));
        for (auto* value:list) std::printf(" %u",value?U(value-values):slots);
    }
    void Reset() { std::vector<CUnitCommand*>{}.swap(list); }
};
} // namespace orderpointers

int main(int argc,char** argv) {
    return orderpointers::Cases<orderpointers::Native>(argc,argv);
}
