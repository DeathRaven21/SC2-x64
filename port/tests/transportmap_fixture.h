#pragma once
#include "transportpoints_fixture.h"
#include <algorithm>
#include <string>

namespace transportmap {
using transportpoints::Item;
using transportpoints::Check;
using transportpoints::U;
using floats::Print;

inline void Name(const std::string& key) {
    std::printf("%u:%s ",U(key.size()),key.c_str());
}
template<class Tree>
int Run(int argc,char** argv) {
    Tree::Setup();
    U n=argc>1 ? U(std::atoi(argv[1])):1024;
    floats::Random rng{0x6aa780};
    for (U i=0;i<n;++i) {
        std::printf("%u ",i);
        Tree tree;
        std::array<std::string,13> keys{
            "", "A", "Aa", "Bone", "Bone_0", "Bone_1", "Bone_10", "Bone_2",
            "Transport_Mount", "Transport_Mount0", "Transport_Mount1",
            "zz", "zz_ThisIsALongerAttachmentGroupForTransport"
        };
        if (i%3==1) std::reverse(keys.begin(),keys.end());
        if (i%3==2)
            for (U j=0;j<keys.size();++j) std::swap(keys[j],keys[rng.Next()%keys.size()]);
        U count=(i/3)%(keys.size()+1);
        for (U j=0;j<count;++j) {
            transportpoints::Sample sample(i+j,rng);
            tree.Add(keys[j],sample.points.data(),sample.size);
            if ((j+i)%3==1) tree.Add(keys[j],sample.points.data()+8,4);
        }
        tree.Dump();
        for (const auto& key:keys) tree.Find(key);
        for (auto key:{"A0","Bone_11","Transport_Mount2","zzz"}) tree.Find(key);
        if (count) tree.Erase(rng.Next()%count--);
        tree.Dump();
        U first=rng.Next()%(count+1),last=first+rng.Next()%(count-first+1);
        tree.Erase(first,last);
        tree.Dump();
        while (count>last-first && (i&1)) {
            tree.Erase(rng.Next()%(count-last+first));
            --count;
        }
        tree.Erase(0,count-last+first);
        tree.Dump();
        std::putchar('\n');
    }
    return 0;
}
} // namespace transportmap
