#include "../src/moho/DebugDraw.h"
#include "worldtext_fixture.h"
#include <stdexcept>

namespace worldtext {
struct Native {
    Moho::draw::DebugDraw q;
    static void Init() {}
    explicit Native(unsigned capacity) { q.worldText.reserve(capacity); }
    void Append(Vec o,Vec x,Vec y,const char* text,int height,U color) {
        q.AddWorldText(o,x,y,text,height,color);
    }
    void Insert(unsigned where,unsigned source) {
        auto& v=q.worldText;
        auto it=v.insert(v.begin()+where,v[source]);
        Check(it==v.begin()+where);
    }
    void Show(unsigned size,unsigned n) {
        Check(q.worldText.size()==size);
        for (const auto& item:q.worldText) Print(item);
        const auto copy=q.worldText[n%size];
        Print(copy);
    }
    void Clear() { q.Clear(); Check(q.worldText.empty()); }
    static void Finish() {
        decltype(q.worldText) items;
        try { items.reserve(items.max_size()+1); }
        catch (const std::length_error&) { return; }
        std::abort();
    }
};
} // namespace worldtext
int main(int argc,char** argv) { return worldtext::Run<worldtext::Native>(argc,argv); }
