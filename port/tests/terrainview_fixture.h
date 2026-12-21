#pragma once
#include "mapdata_fixture.h"
#include <algorithm>
#include <array>
#include <string>

namespace terrainview {
using namespace mapdata;

inline void Trace(const char* name) {
    if (!name) name="";
    Print(Digest(name,std::strlen(name)));
}

// Build a relocated, two-section file with three-node trees. The mesh is
// packed like a map resource, with indices relative to each material base.
inline void Generate(Reader& reader,unsigned trial,unsigned malformed=0) {
    const unsigned n=3+trial%4;
    const unsigned chunks=20,mats=chunks+108*n,nodes=mats+84*n;
    Bytes b(nodes+3*56*n,0);
    std::vector<U> slots;
    auto ptr=[&](unsigned off,U p) { Put(b,off,p);slots.push_back(off); };
    auto str=[&](unsigned off,const char* s) {
        if (!s) { ptr(off,~0u);return; }
        ptr(off,U(b.size()));
        b.insert(b.end(),s,s+std::strlen(s)+1);
    };
    Put(b,0,6); Put(b,4,n);ptr(8,chunks);Put(b,12,n);ptr(16,mats);
    for (unsigned i=0;i<n;++i) {
        const U t=chunks+i*108,m=mats+i*84,root=nodes+i*168;
        Put(b,t,200);Put(b,t+4,30);Put(b,t+8,Bits(200));
        Put(b,t+12,i*6);Put(b,t+16,i*1800);
        ptr(t+32,root);
        for (U off:{44,64,84}) for (U k=0;k<3;++k) ptr(t+off+k*4,~0u);
        float x=float((trial*37+91*i)%800);
        Put(b,t+96,Bits(x+56));Put(b,t+104,Bits(320));
        for (unsigned j=0;j<3;++j) {
            U p=root+j*56;
            Put(b,p,Bits(x+(j==2?64:0)));Put(b,p+4,Bits(-4));Put(b,p+8,Bits(256));
            Put(b,p+12,Bits(x+(j==1?48:112)));Put(b,p+16,Bits(20));Put(b,p+20,Bits(384));
            Put(b,p+24,j!=0);Put(b,p+28,j!=0);
            Put(b,p+32,j==2?3:0);Put(b,p+36,j==1?2:5);
            Put(b,p+40,j==2?900:0);Put(b,p+44,j?300:600);
            ptr(p+48,j?~0u:root+56);ptr(p+52,j?~0u:root+112);
        }
        bool water=i==1 || (i==4 && trial%3==0);
        str(m,water?"sea":"ground");
        str(m+4,water?"/effects/water.hlsl":nullptr);
        str(m+8,water?(trial&1?"water":"Water"):nullptr);
        str(m+20,water?"WaterState":nullptr);
        bool hasMacro=(i+trial)%3!=0;
        Put(b,m+12,hasMacro);
        if (hasMacro) {
            while (b.size()%4) b.push_back(0);
            U d=U(b.size());b.resize(d+8);
            ptr(m+16,d);
            str(d,i==2?"INFINITE_DISTANCE":i==1 && trial%4?"REFLECT":i==0?"ALPHA_TEST":i==3?"alpha_test":"BLENDING");
            str(d+4,trial%7?"1":"0");
        } else ptr(m+16,~0u);
        Put(b,m+24,Bits(float(i)*.01f));Put(b,m+28,Bits(-.125f));
        static const char* const slices[]{
            "/maps/demo/light.dds","light.dds.old.dds","a.DDS","noextension",
            ".dds","",nullptr,"/textures/rnm.dds"
        };
        for (unsigned k=0;k<13;++k) {
            auto path="/textures/layer_"+std::to_string(k)+".dds";
            const unsigned choice=(trial*71+i*31+k*23)%11;
            str(m+32+4*k,k==10?slices[(trial+i)%8]:choice<3?nullptr:choice==3?"":path.c_str());
        }
    }
    while (b.size()%32) b.push_back(0);
    U gpu=U(b.size()),vb=20,ib=vb+32*n*6;
    b.resize(gpu+ib+4*n*1800);
    Put(b,gpu,3);Put(b,gpu+4,6*n);ptr(gpu+8,vb);Put(b,gpu+12,n*1800);ptr(gpu+16,ib);
    for (unsigned i=0;i<6*n;++i) {
        Put(b,gpu+vb+32*i,Bits(float(i)));
        Put(b,gpu+vb+32*i+20,trial*151+i);
    }
    for (unsigned i=0;i<1800*n;++i) Put(b,gpu+ib+4*i,i%3+(i/900%2)*3);
    switch (malformed) {
    case 1: Put(b,nodes+48,nodes);break;                       // cycle
    case 2: Put(b,nodes+52,nodes+56);break;                    // repeated child
    case 3: Put(b,nodes+44,0xffffffff);break;                  // draw count
    case 4: Put(b,nodes+56+40,1800);break;                     // child outside parent
    case 5: Put(b,gpu+ib,0xffffffff);break;                    // invalid index
    case 6: Put(b,gpu+4,0xffffffff);break;                     // vertex span
    case 7: Put(b,chunks+16,0xffffffff);break;                 // index base
    case 8: Put(b,12,n+1);break;                               // extra material
    case 9: Put(b,mats+12,0xffffffff);break;                   // defines
    case 10: Put(b,0,7);break;                                 // version
    }
    std::sort(slots.begin(),slots.end());
    auto& file=reader.data;
    file.assign(32+((4*(slots.size()+2)+31)&~std::size_t(31)),0);
    std::memcpy(file.data(),"MFDB",4);
    Put(file,4,7);Put(file,8,2);Put(file,24,U(slots.size()));Put(file,28,2);
    unsigned pos=32;
    for (U v:slots) { Put(file,pos,v);pos+=4; }
    Put(file,pos+4,gpu);
    AppendStoredBody(file,b);
}

template<class View,class Camera>
int Run(int argc,char** argv) {
    bool real=argc>1 && !std::strcmp(argv[1],"--maps");
    if (real) _setmode(_fileno(stdin),_O_BINARY);
    unsigned count=argc>1?unsigned(std::atoi(argv[1])):256;
    Reader reader;
    for (U i=0;real || i<count;++i) {
        if (real) {
            if (!reader.Input()) break;
        } else Generate(reader,i);
        File file(reader);
        std::int64_t ticks=0;
        U bytes=0;
        Check(!file.Load("terrain",ticks,bytes) && file.Count()==2);
        View scene(file);
        scene.Describe();
        Camera camera;
        bool reflect=(i%3)==1;
        for (unsigned step=0;step<6;++step) {
            float x=float((i*19+step*61)%936);
            Vector3 center=step==0?Vector3{512,0,512}:Vector3{x,0,304};
            if (step==5) center={-4096,0,-4096};
            if (step==2 || step==4) {
                camera.SetFPS(16.f/9);
                camera.SetLookAt(center+Vector3{18,120,92},center,{0,1,0});
            } else {
                camera.SetOrthographic(step?168:2048,step?94:2048,1,3000);
                camera.SetLookAt(center+Vector3{0,800,0},center,{0,0,-1});
            }
            Vector3 alt{481,120,320};
            if (step==3) reflect=false;
            Print(U(scene.Cull(camera,alt,step%2,reflect)));Print(U(reflect));
            scene.TraceViews();
        }
        std::putchar('\n');
        if (real) std::fflush(stdout);
    }
    return 0;
}
} // namespace terrainview
