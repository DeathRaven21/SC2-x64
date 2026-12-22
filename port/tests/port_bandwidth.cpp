#include "bandwidth_fixture.h"
#include "../src/moho/BandwidthGraph.h"
#include "../src/moho/ClientManager.h"
#include "../src/moho/SceneRender.h"
#include "gpg/Platform.h"

void PLAT_QueryPerformanceCounter(int64_t* p) { *p=bandwidth::now; }
void PLAT_QueryPerformanceFrequency(int64_t* p) { *p=bandwidth::frequency; }

namespace bandwidth {
using namespace Moho;
NetStats Data(const Trial& trial,U channel,int duration) {
    NetStats s;
    s.end=trial.End(channel);
    s.begin=s.end-duration*1000;
    trial.Stats(channel,duration,[&](U d,uint64_t at,int size){ s.entries.push_back({d,at,size}); });
    return s;
}
struct Connector final : CNetNullConnector {
    const Trial* trial=nullptr;
    NetStats GetStats(int duration) override { return Data(*trial,1,duration); }
    void Release() override {}
};
struct Manager final : CClientManagerImpl {
    Manager():CClientManagerImpl(0,0,false) {}
    const Trial* trial=nullptr;
    std::weak_ptr<INetConnector> connection;
    std::weak_ptr<INetConnector> Connector() const override { return connection; }
    NetStats GetStats(int duration) const override { return Data(*trial,0,duration); }
};
struct Native final : draw::BandwidthGraph::Canvas {
    draw::BandwidthGraph graph;
    std::shared_ptr<Connector> connection=std::make_shared<Connector>();
    Manager manager;
    const Trial* trial=nullptr;
    void Font(int size,const char* face) override { std::printf("F%d %s ",size,face); }
    float Ascent() const override { return trial->ascent; }
    float Descent() const override { return trial->descent; }
    float Width(const char* text) override {
        Check(!std::strcmp(text,"10000"));
        return trial->measure;
    }
    void Text(const char* text,TextureUV pos,U color) override {
        std::printf("[%s] ",text);
        Print(pos); Print(color);
    }
    void Solid(U color) override { Print(color); }
    void Quad(const TextureVertex& a,const TextureVertex& b,const TextureVertex& c,const TextureVertex& d) override {
        Print(a); Print(b); Print(c); Print(d);
    }
    void Line(const TextureVertex& a,const TextureVertex& b) override { Print(a); Print(b); }
    void Draw(const Trial& s) {
        trial=connection->trial=manager.trial=&s;
        manager.connection=s.live?connection:nullptr;
        draw::SceneRenderSettings::bandwidthDisplaySeconds=s.seconds;
        draw::SceneRenderSettings::bandwidthDisplayKernel=s.kernel;
        graph.Draw(*this,s.driver && s.manager?&manager:nullptr,s.x,s.y,s.width,s.height);
        Check(connection.use_count()==1);
        Print(graph.scale); Print(graph.updated.mStart);
    }
};
} // namespace bandwidth
int main(int argc,char** argv) {
    return bandwidth::Run<bandwidth::Native>(argc,argv);
}
