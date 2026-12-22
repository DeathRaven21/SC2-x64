#include "scenemovie_native.h"
using BaseIO=gpg::BdfIO;
using File=gpg::Bdf;
#include "uiscene_fixture.h"

namespace scenemovie {
struct Native {
    Sample data;
    const char* args[2]{"game","/NoMovie"};
    CommandLine disabled{2,args};
    MauiMovieHost host{nullptr,[this]{return std::make_unique<Player>(data);}};
    ui::Scene scene;
    ui::Element label;
    std::unique_ptr<ui::SceneMovie> movie;
    explicit Native(U n):data(n) {
        uiscene::Packed p;
        p.Space(152);
        Put(p.raw,0,1280);Put(p.raw,4,720);
        const U pos=p.Space(120),r=p.Space(28);
        Put(p.raw,80,1);p.Link(84,pos);
        p.Link(pos+16,r);
        Put(p.raw,r,U(data.Left()));Put(p.raw,r+4,U(data.Right()));
        Put(p.raw,r+8,U(data.Top()));Put(p.raw,r+12,U(data.Bottom()));
        Put(p.raw,r+16,n*0x73e91u);Put(p.raw,r+20,~(n*0x73e91u));
        Put(p.raw,r+24,Bits(data.Rotation()));
        p.String(pos+20,"op_movie");
        p.String(pos+24,"");
        Put(p.raw,pos+28,1);
        Put(p.raw,pos+32,1);
        if (data.Path()) p.String(pos+108,data.Path());else Put(p.raw,pos+108,~U(0));
        Put(p.raw,pos+112,Bits(data.Opacity()));
        Put(p.raw,pos+116,(n/2)%3);
        uiscene::Memory io;
        if (!n) {
            io.data=uiscene::Generate(0);
            File old(io);
            std::int64_t offset=0;
            U used=0;
            Check(!old.Load("old",offset,used) && scene.Load(old));
        }
        io.data=p.Finish();
        File f(io);
        std::int64_t start=0;
        U bytes=0;
        Check(!f.Load("fixture",start,bytes) && scene.Load(f));
        auto* node=scene.Find("op_movie");
        Check(node && node->kind==ui::Kind::Movie);
        Check(node->mUnknown18==n*0x73e91u && node->mUnknown1C==~(n*0x73e91u));
        Check(Bits(node->rotation)==Bits(data.Rotation()) && Bits(node->style.opacity)==Bits(data.Opacity()));
        movie=std::make_unique<ui::SceneMovie>(*node,&host);
        movie->label=data.Label()?&label:nullptr;
        movie->audio=data.Audio();
        movie->subtitle=data.Subtitle();
    }
    bool Open(const char* name,bool fit,bool stream) { return movie->Open(name,fit,stream); }
    void Play() { movie->Play(); }
    void Stop() { movie->Stop(); }
    void Pause(bool value) { movie->Pause(value); }
    void Suspend(bool value) { movie->Suspend(value); }
    void Disabled(bool value) { host.commandLine=value?&disabled:nullptr; }
    void Update() { movie->Update(); }
    void Draw() {
        shapes::Session batch;
        movie->Draw(batch);
        batch.Flush();
    }
    void Inspect() {
        auto& m=*movie;
        auto& r=m.node.rect;
        scenemovie::Inspect(bool(m.player),m.playing,m.loop,m.suspended,m.path.c_str(),
                            r.x0,r.x1,r.y0,r.y1,m.node.style.opacity,m.node.rotation,label.style.text.c_str());
    }
};
} // namespace scenemovie

int main(int argc,char** argv) { return scenemovie::Run<scenemovie::Native>(argc,argv); }
