#include "DriverOverlay.h"
#include "ClientManager.h"
#include "OverlayBatchRenderer.h"
#include "SimSaveDriver.h"
#include "gpg/Str.h"
#include <cmath>
#include <limits>
#include <stdexcept>

namespace Moho {
namespace {
constexpr uint32_t white=0xffffffffu;
TextureVertex Vertex(float x,float y,uint32_t color=white) { return {{x,y,0},color,{0,0}}; }
void Label(TimeBarRenderer& renderer,const std::string& text,float x,float y) {
    renderer.Text(text.c_str(),{x,y,0},{1,0,0},{0,-1,0},white,
                  std::numeric_limits<float>::quiet_NaN());
}
} // namespace

void SimSaveDriver::DrawTiming(PrimBatcher& batch) const {
    BatchRenderer renderer(batch);
    DriverOverlay{Timing(),0,0,0}.DrawTiming(renderer);
}

void DriverOverlay::DrawTiming(TimeBarRenderer& renderer) const {              // 0x86c8e0
    using gpg::STR_Printf;
    renderer.Font(20,"Arial");
    Label(renderer,STR_Printf("Latest Spike: %.1f ms",double(timing.samples.Maximum())),2,124);
    Label(renderer,STR_Printf("Ave Sim: %.1f ms",double(timing.samples.Median())),2,148);
    Label(renderer,STR_Printf("> 100: %d ",int(timing.over100)),2,172);
    Label(renderer,STR_Printf("> 500: %d ",int(timing.over500)),2,196);
    Label(renderer,STR_Printf("> 1000: %d ",int(timing.over1000)),2,220);
}

void SimSaveDriver::DrawClients(PrimBatcher& batch,float x,float y,float anchorX,float anchorY) const {
    Lock lock(mDriver.mCommandLock);
    BatchRenderer renderer(batch);
    const DriverOverlay view{mTiming,mNextBeat,mDriver.mBeat,unsigned(mFrames.Size())};
    view.DrawClients(renderer,mDriver.Clients(),x,y,anchorX,anchorY);
}

void DriverOverlay::DrawClients(TimeBarRenderer& renderer,IClientManager& manager,
                                 float x,float y,float anchorX,float anchorY) const { // 0x86ccc0
    using gpg::STR_Printf;
    const auto font=renderer.Font(10,"Courier New");
    const unsigned count=manager.ClientCount();
    if (count>0x0fffffffu-7) throw std::length_error("vector<T> too long");      // 0x86fb30
    using Strings=std::vector<std::string>;
    std::vector<Strings> columns(count+7);
    const unsigned dispatched=next-1;
    const char* titles[]={"",""," ping"," maxsp"," data"," behind"," avail"};
    for (unsigned i=0;i<7;++i) columns[i].emplace_back(titles[i]);
    for (unsigned i=0;i<count;++i) columns[i+7].push_back(STR_Printf(" %3d",int(i)));
    for (unsigned i=0;i<count;++i) {
        auto& client=*manager.Client(i);
        columns[0].push_back(STR_Printf("%d: ",int(i)));
        columns[1].push_back(client.mNickname);
        if (!client.Active()) {
            for (unsigned j=2;j<columns.size();++j) columns[j].emplace_back();
            continue;
        }
        const auto remote=client.LatestBeatDispatchedRemote();
        columns[2].push_back(STR_Printf(" %7.3fms",double(client.Latency())));
        columns[3].push_back(STR_Printf(" %+3d",client.SpeedLimit()));
        columns[4].push_back(STR_Printf(" %3d",int(client.QueuedBeat()-dispatched)));
        columns[5].push_back(STR_Printf(" %3d",int(dispatched-remote)));
        columns[6].push_back(STR_Printf(" %3d",int(client.AvailableBeatRemote()-remote)));
        const auto& ack=client.LatestAckReceived();
        for (unsigned j=0;j<count;++j) {
            if (manager.Client(j)->Active())
                columns[7+j].push_back(STR_Printf(" %3d",int(ack[j]-remote)));
            else columns[7+j].emplace_back();
        }
    }

    Strings summary;
    const auto available=manager.AvailableBeat();
    summary.push_back(STR_Printf("inflight: %d, available: %d, queued: %d",
        int(issued-1-available),int(available-dispatched),int(queued)));
    summary.push_back(STR_Printf("sim time: %.3f, max speed=%+d",
        double(timing.samples.Median()),timing.speedLimit));
    const int actual=manager.EffectiveGameSpeed();
    summary.push_back(STR_Printf("desired speed: %+d, actual speed: %+d",manager.GameSpeed(),actual));
    summary.push_back("bottleneck: "+manager.WaitStatus().ToString());

    float width=6.f;
    std::vector<float> widths(columns.size());
    for (unsigned i=0;i<columns.size();++i) {
        for (const auto& cell:columns[i]) {
            float value=renderer.Width(cell.c_str());
            if (value>widths[i]) widths[i]=value;
        }
        width+=widths[i];
    }
    for (const auto& line:summary) {
        float value=renderer.Width(line.c_str())+6.f;
        if (value>width) width=value;
    }
    const unsigned rows=unsigned(columns[0].size()+summary.size());
    const float height=float(double(font.height)*rows+double(font.externalLeading)*(rows-1)+6.);
    // The right and bottom coordinates still use the unrounded x87 values.
    const double originX=double(x)-std::floor(double(width)*anchorX);
    const double originY=double(y)-std::floor(double(height)*anchorY);
    const float left=float(originX),top=float(originY);
    const float right=float(originX+width),bottom=float(originY+height);
    constexpr uint32_t bg=0x80000000u;
    renderer.Solid(white);
    renderer.Quad(Vertex(left,top,bg),Vertex(left,bottom,bg),Vertex(right,bottom,bg),Vertex(right,top,bg));

    const float advance=font.externalLeading+font.height;
    float baseline=font.ascent+top+3.f;
    for (const auto& line:summary) {
        Label(renderer,line,left+3.f,baseline);
        baseline+=advance;
    }
    for (unsigned row=0;row<columns[0].size();++row) {
        float pen=left+3.f;
        for (unsigned i=0;i<columns.size();++i) {
            const auto& cell=columns[i][row];
            float pos=pen;
            if (i>=2) pos+=widths[i]-renderer.Width(cell.c_str());
            Label(renderer,cell,pos,baseline);
            pen+=widths[i];
        }
        baseline+=advance;
    }
    renderer.Solid(white);
    renderer.Line(Vertex(left,top),Vertex(right,top));
    renderer.Line(Vertex(right,top),Vertex(right,bottom));
    renderer.Line(Vertex(right,bottom),Vertex(left,bottom));
    renderer.Line(Vertex(left,bottom),Vertex(left,top));
}
} // namespace Moho
