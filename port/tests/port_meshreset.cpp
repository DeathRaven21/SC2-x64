#include "meshreset_fixture.h"
#include "MeshRenderer.h"
#include "UnitStreams.h"
#include "SimVectorCount.h"

namespace reset {
using namespace Moho;
using namespace Moho::draw;

struct Model final : MeshRenderer::Owner {
    std::unique_ptr<UnitStreams> levels[4];
    void ResetStreams(bool release) override {
        for (auto& b:levels) {
            if (release) b.reset();
            else if (b) b->Reset();
        }
    }
};
struct Native {
    static void Setup() {
        auto& renderer=MeshRenderer::Get();
        Check(renderer.Empty() && &renderer==&MeshRenderer::Get());
        for (auto capacity:{&SimVectorAppendCapacity<40>,&SimVectorAppendCapacity<8>}) {
            auto limit=capacity==&SimVectorAppendCapacity<40>?0x6666666u:0x1fffffffu;
            Check(capacity(limit-1)==limit);
            try { capacity(limit); Check(false); }
            catch (const std::length_error& e) { Check(std::string(e.what())=="vector<T> too long"); }
        }
    }
    static void Finish() {}
    Model models[4];
    MeshRenderer renderer;
    Native() {
        for (U i=0;i<Owners();++i) models[i].Attach(renderer);
        Reload();
    }
    void Reload() {
        for (U i=0;i<Owners();++i)
            for (U j=0;j<Levels(i);++j) {
                auto& b=models[i].levels[j];
                b=std::make_unique<UnitStreams>();
                b->capacity=Capacity(i,j);
                b->perBatch=b->capacity;
            }
    }
    void Fill(U index) {
        auto& p=renderer.passes[index];
        for (U i=0;i<Entries(index);++i) {
            U pos=Position(i,index);
            UnitQueue::Entry value{{int(103*i),bool(i&1),nullptr,i+3,0,0,71*i,int(i)},nullptr};
            UnitQueue::Pass::Span span{i*3,i*3+2};
            auto& item=p.InsertEntry(pos,Alias(i)?p.entries[i/2]:value);
            Check(&item==&p.entries[pos]);
            p.InsertSpan(pos,Alias(i)?p.spans[i/2]:span);
            ++p.count;
        }
        auto first=p.entries.size()/4,last=p.entries.size()/2;
        auto it=p.entries.erase(p.entries.begin()+first,p.entries.begin()+last);
        Check(it==p.entries.begin()+first);
        for (const auto& e:p.entries) {
            auto& k=e.key;
            Entry(k.water,k.sortOrder,k.lights,k.secondaryColor,k.animated);
        }
        for (auto r:p.spans) Span(U(r.first),U(r.second));
        if (index==2 && trial%5==3) {
            p.entries.clear();
            p.spans.clear();
        }
    }
    void Snapshot() {
        std::printf(" %d",renderer.Empty());
        for (U i=0;i<Owners();++i)
            for (U j=0;j<Levels(i);++j) {
                auto& b=models[i].levels[j];
                std::printf(" %d:%u",bool(b),b?b->capacity:0);
            }
        for (auto& p:renderer.passes)
            Pass(p.count,U(p.entries.size()),U(p.entries.capacity()),U(p.spans.size()),U(p.spans.capacity()));
    }
    void ResetOne() {
        models[0].ResetStreams(false);
        if (Owners()>1) models[1].ResetStreams(true);
    }
    void Reattach() { models[trial%Owners()].Attach(renderer); }
    void Reset(U mode) {
        if (mode==1) renderer.ReleaseStreams();
        else renderer.Reset(mode==2);
    }
};
} // namespace reset

int main(int argc,char** argv) { return reset::Run<reset::Native>(argc,argv); }
