#include "neuraltext_fixture.h"
#include "../src/moho/DebugDraw.h"
#include <stdexcept>

namespace neuraltext {
using Draw=Moho::draw::DebugDraw;
struct Native {
    std::vector<Draw::ScreenText> data;
    static void Setup() {
        std::vector<Draw::ScreenText> empty;
        bool length=false;
        try { empty.reserve(empty.max_size()+1); }
        catch (const std::length_error&) { length=true; }
        Check(length && empty.empty());
    }
    Native(U n,bool) { data.reserve(n); }
    void Insert(U index,const Entry& item) {
        Draw::ScreenText value{{item.x,item.y},item.name,item.height,item.color};
        auto it=data.insert(data.begin()+index,value);
        Check(U(it-data.begin())==index);
    }
    void Alias(U index,U from) {
        auto it=data.insert(data.begin()+index,data[from]);
        Check(U(it-data.begin())==index);
    }
    void Dump() const {
        for (auto& value:data)
            Record(Bits(value.origin.x),Bits(value.origin.y),value.text.c_str(),value.height,value.color);
    }
    void Truncate(U count) { data.resize(count); }
};
} // namespace neuraltext
int main(int argc,char** argv) { return neuraltext::Run<neuraltext::Native>(argc,argv); }