#include "../src/moho/BitmapControls.h"
#include "bitmapctrl_fixture.h"

namespace bitmapctrl {
using namespace Moho;
static WindowBitmap images[4];
static unsigned Index(const WindowBitmap& image) {
    for (unsigned i=0;i<4;++i) if (images[i].data==image.data) return i;
    std::abort();
}
static void CheckImages() {
    for (unsigned i=1;i<4;++i) {
        Check(images[i].data.use_count()<=1);
        images[i].data=std::make_shared<WindowBitmapData>(WindowBitmapData{tileW[i],tileH[i],i>1?i:0});
    }
    for (const auto& image:images)
        std::printf("%d/%d/%d ",image.IsOk(),image.Width(),image.Height());
}
static struct Host : BitmapControlHost,BitmapDC {
    WBitmapPanel* panel=nullptr;
    WBitmapCheckBox* button=nullptr;
    void CreatePanel(WBitmapPanel& p,Handle parent,int id,WindowPoint xy,WindowSize wh,
                     unsigned style,const wchar_t* name) override {
        panel=&p;
        Create(false,unsigned(parent),id,0,xy.x,xy.y,wh.width,wh.height,style,name);
    }
    void CreateButton(WBitmapCheckBox& c,Handle parent,int id,const WindowBitmap& b,WindowPoint xy,
                      WindowSize wh,unsigned style,const wchar_t* name) override {
        button=&c;
        Create(true,unsigned(parent),id,Index(b),xy.x,xy.y,wh.width,wh.height,style,name);
    }
    void DrawBitmap(const WindowBitmap& b,int x,int y,bool mask) override { Draw(Index(b),x,y,mask); }
    WindowSize ClientSize(WBitmapPanel& p) override {
        Check(panel==&p);
        std::printf("S");
        return {clientW,clientH};
    }
    void Snapshot(char op,WBitmapCheckBox& c) {
        Check(button==&c);
        Update(op,c.Checked(),Index(c.NormalBitmap()),Index(c.SelectedBitmap()),
               images[1].data.use_count(),images[2].data.use_count(),images[3].data.use_count());
    }
    void UpdateBitmaps(WBitmapCheckBox& c) override { Snapshot('U',c); }
    void Refresh(WBitmapCheckBox& c,bool erase,const WindowRect* rect) override {
        Check(erase && !rect);
        Snapshot('R',c);
    }
    void DestroyPanel(WBitmapPanel& p) override {
        Check(panel==&p);
        panel=nullptr;
        std::printf("p ");
    }
    void DestroyButton(WBitmapCheckBox& c) override { Snapshot('b',c);button=nullptr; }
} host;

static void Tile(unsigned i,int x,int y,int w,int h) {
    TileBitmap(host,images[i],{x,y,w,h});
}
static void Panel(unsigned parent,int index) {
    WindowBitmap bitmap;
    WBitmapPanel panel(host,parent,index<0?nullptr:&bitmap);
    for (unsigned j=0;j<4;++j) {
        if (index>=0) bitmap=images[(index+j)%4];
        bool skip=(trial+j)%2;
        host.panel->OnEraseBackground(host,skip);
        std::printf("E%d ",skip);
    }
}
static void Button(unsigned parent,int id,unsigned normal,unsigned selected) {
    WBitmapCheckBox c(host,parent,id,images[normal]);
    host.Snapshot('N',c);
    c.SetSelectedBitmap(images[selected]);
    for (unsigned j=0;j<9;++j) {
        bool skip=false;
        if (j==5) c.SetNormalBitmap(images[(normal+1)%4]);
        if (j%3==2) host.button->OnButton(skip);
        else c.SetChecked(((trial>>j)&1)!=0);
        host.Snapshot(skip?'C':'S',c);
    }
}
static void CheckInvalidSizes() {
    struct Fail : BitmapDC {
        void DrawBitmap(const WindowBitmap&,int,int,bool) override { std::abort(); }
    } dc;
    for (int n:{-1,0}) {
        WindowBitmap a{std::make_shared<WindowBitmapData>(WindowBitmapData{n,3,1})};
        WindowBitmap b{std::make_shared<WindowBitmapData>(WindowBitmapData{3,n,1})};
        TileBitmap(dc,a,{0,0,5,5});
        TileBitmap(dc,b,{0,0,5,5});
    }
}
} // namespace bitmapctrl

int main(int argc,char** argv) {
    bitmapctrl::CheckInvalidSizes();
    return bitmapctrl::Run(argc>1?unsigned(std::atoi(argv[1])):2048);
}
