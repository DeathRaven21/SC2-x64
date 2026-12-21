#pragma once
#include "geometree_fixture.h"
#include <algorithm>

namespace geobuild {
using gpg::Vector3;
using gpg::AxisAlignedBox;
using floats::Print;
using Index=unsigned;

struct Case {
    Index render=10,collision=2,prefix=0;
    float diagonal=40;
    AxisAlignedBox box{{-12,-20,-30},{50,60,80}};
    std::vector<Vector3> vertices;
    std::vector<Index> indices;

    void Add(Vector3 a,Vector3 b,Vector3 c) {
        Index i=Index(vertices.size());
        vertices.insert(vertices.end(),{a,b,c});
        indices.insert(indices.end(),{i,i+1,i+2});
    }
};

inline int warnings=0;
inline void Warning(const char* message) {
    if (std::strcmp(message,"Degenerate triangle detected while building Geometree!!!  Triangle will be ignored\n"))
        std::abort();
    ++warnings;
}

template<class Tree,class Iterator>
void Trace(const Tree& tree,bool ok,Iterator first,Iterator last) {
    std::printf("%d %d ",ok,warnings);
    Print(tree.centroid);
    geo::Trace(*tree.root);
    for (;first!=last;++first) std::printf("%u ",*first);
    std::puts("");
    warnings=0;
}
void Test(const Case& c);

inline int Run(int argc,char** argv) {
    int count=argc>1 ? std::atoi(argv[1]) : 512;
    floats::Random random{0x490350};
    for (int i=0;i<count;++i) {
        Case c;
        c.prefix=random.Next()%6;
        c.render=random.Next()%25;
        c.collision=random.Next()%8;
        c.diagonal=float(random.Next()%200);
        auto next=[&]() {
            return Vector3{random.Value()*.05f,random.Value()*.05f,random.Value()*.05f};
        };
        c.box={next(),next()};
        for (int k=0;k<3;++k)
            if (c.box.low[k]>c.box.high[k]) std::swap(c.box.low[k],c.box.high[k]);
        int n=1+int(random.Next()%36);
        switch (i%16) {
        case 0: break;
        case 1:
            c.Add({},{},{});
            c.Add({1,2,3},{2,4,6},{3,6,9});
            break;
        case 2:
            for (float v:{.000099f,.0001f,.000101f})
                c.Add({},{v,0,0},{0,1,0});
            break;
        case 3:
            for (float v:{.000099f,.0001f,.000101f}) {
                c.Add({},{100,0,0},{0,v,0});
                c.Add({},{100,0,0},{100,v,0});
            }
            break;
        case 4:
            c.diagonal=5;
            c.collision=1;
            c.Add({},{3,0,0},{0,4,0});
            break;
        case 5:
            for (int j=0;j<n;++j) c.Add({-1,0,0},{1,0,0},{0,1,0});
            c.collision=0;
            break;
        case 6: case 7:
            c.collision=1;
            c.render=6;
            c.diagonal=(i%16==6) ? 100.f : 0.f;
            for (int j=0;j<=n;++j) {
                c.vertices.push_back({float(j),0,0});
                c.vertices.push_back({float(j),1,0});
                if (j) {
                    Index p=Index(2*j);
                    c.indices.insert(c.indices.end(),{p-2,p-1,p,p,p-1,p+1});
                }
            }
            break;
        case 8: case 9:
            for (int j=0;j<n+2;++j) c.vertices.push_back(next());
            for (int j=0;j<n*3;++j) c.indices.push_back(random.Next()%unsigned(n+2));
            break;
        case 10:
            c.Add({-0.f,0.f,-0.f},{1.f,-0.f,0.f},{.5f,.0002f,-0.f});
            c.Add({2,1,3},{2,1,2},{2,2,3});
            c.collision=0;
            break;
        default:
            for (int j=0;j<n;++j) {
                auto a=next();
                float scale=(i&1) ? 1.f : .02f;
                c.Add(a,a+next()*scale,a+next()*scale);
            }
        }
        for (int j=0;j<i%3;++j) c.indices.push_back(~0u);
        Test(c);
    }
    return 0;
}
} // namespace geobuild
