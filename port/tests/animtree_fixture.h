#pragma once
#include "animser_fixture.h"
#include "flatten_tree.h"
#include <fcntl.h>
#include <io.h>

namespace animtest {
inline std::string TreeInput(int i) {
    auto n=i%9;
    std::string s="input={StartStateID="+std::to_string(n-1)+",AnimTreeStates={";
    const char* nodes[]={"'BasicAnim'","'Messenger'","'Linkup'","'EANT_BasicAnim'","1"};
    for (int j=0;j<n;++j) {
        s+="{StateName='state/name/longer/than/inline/"+std::to_string(j)+"',StateID="+std::to_string(j)+
            ",ParentID="+std::to_string(j-1)+",NodeType="+nodes[(i+j)%5]+",Transitions={";
        for (int k=0;k<(i+j)%5;++k)
            s+="{EventName='transition_event"+std::to_string(k)+"',TargetStateID="+std::to_string((j+k)%n)+"},";
        s+="},NodeData={Looping=true,ScaleByMovementSpeed=false,PlaybackWithMovementDir=true,RandomStartFrame=";
        s+=j%2 ? "true" : "false";
        s+=",StartAtFrame="+std::to_string(i-j)+"}},";
    }
    return s+"}}";
}

template<class Driver> int Trees(int argc,char** argv) {
    Driver d;
    d.Metadata();
    d.Run(abilitytypes::Format);
    if (argc>1 && std::string(argv[1])=="--input") {
        _setmode(_fileno(stdin),_O_BINARY);
        std::string path,kind;
        while (d.Read(path,kind)) {
            Check(kind=="AnimTreeBlueprint");
            d.Make(path);
            d.Run(FlattenTree);
            d.Apply();
            d.Print();
            d.Drop(false);
        }
        return 0;
    }
    int n=argc>1 ? std::atoi(argv[1]) : 128;
    for (int i=0;i<n;++i) {
        d.Make("test/"+std::to_string(i));
        for (int k:{i,i+4}) {
            d.Run(TreeInput(k));
            d.Apply();
            d.Print();
        }
        d.Drop(i%2);
    }
    return 0;
}
} // namespace animtest
