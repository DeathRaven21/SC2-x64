#pragma once
#include "meshlods_fixture.h"

namespace uiworld {
using namespace scmtest;
using floats::Bits;

inline void Form(const char* name,const char* category,const char* help) {
    std::printf("%s [%s] %s\n",name,category,help);
}
inline constexpr char intro[]=R"(
M=moho.world_mesh_methods
function say(a) result=result..tostring(a)..',' end
function v3(x) say(x[1]) say(x[2]) say(x[3]) end
function info()
    v3(M.GetInterpolatedPosition(item))
    local s=M.GetInterpolatedSphere(item)
    v3(s.vector) say(s.radius)
    local a=M.GetInterpolatedAlignedBox(item)
    say(a.xMin) say(a.yMin) say(a.zMin)
    say(a.xMax) say(a.yMax) say(a.zMax)
    local b=M.GetInterpolatedOrientedBox(item)
    v3(b.center) v3(b.xAxis) v3(b.yAxis) v3(b.zAxis)
    say(b.xExtent) say(b.yExtent) say(b.zExtent)
    local uv=M.GetInterpolatedScroll(item,0)
    say(uv[1]) say(uv[2])
    uv=M.GetInterpolatedScroll(item,3)
    say(uv[1]) say(uv[2])
end
function setup(j)
    result=''
    item={}
    say(InternalCreateWorldMesh(item)==item)
    say(IsDestroyed(item))
    say(M.IsHidden(item)==nil)
    M.SetMesh(item,false)
    M.SetHidden(item,true)
    M.SetMesh(item,{MeshName='/a.scm',TextureName='path.dds'})
    M.SetMesh(item,{MeshName='/a.scm',ShaderName='unused'})
    M.SetMesh(item,{})
    v3(M.GetInterpolatedPosition(item))
end
function assign(j)
    local description={}
    if j%4==0 then
        description={MeshName='/a.scm',TextureName='material.dds',ShaderName='test'}
    elseif j%4==1 then
        description={MeshName='/a.scm',TextureName='material.dds',ShaderName='other',
                     BlueprintID='ignored',UniformScale=2.25,LODCutoff=35.125,Color='8af203'}
    else
        description={BlueprintID='testbp',IsProp=j%4==3,UniformScale=11,Color='red'}
    end
    M.SetMesh(item,description)
    say(M.IsHidden(item)==nil)
end
function change(j)
    M.SetHidden(item,j%3==0)
    say(M.IsHidden(item)==nil)
    M.SetAuxiliaryParameter(item,j+0.25)
    M.SetFractionCompleteParameter(item,'-1.25')
    M.SetFractionHealthParameter(item,j*0.125)
    M.SetLifetimeParameter(item,j-20)
    if j%3==1 then M.SetColor(item,'2aE03d') elseif j%3==2 then M.SetColor(item,'abc?de') end
    if j%5~=0 then M.SetScale(item,{1,j%4+1,.25}) end
    local position={j%17+5,3,j%31}
    if j%3==2 then M.SetStance(item,position,{0,0,1,0}) else M.SetStance(item,position) end
end
)";
inline void Values(U color,U secondary,const void* axes,U hidden,U complete,U health,U lifetime,U auxiliary) {
    std::printf("%08x %08x ",color,secondary);
    Words(axes,12);
    std::printf(" %d %08x %08x %08x %08x ",hidden,complete,health,lifetime,auxiliary);
}
template<class World> int Run(int argc,char** argv) {
    U n=argc>1?U(std::atoi(argv[1])):512;
    World w;
    w.Script(intro);
    for (trial=0;trial<n;++trial) {
        std::printf("case %u ",trial);
        meshlods::GenerateModel(0);
        w.Begin();
        w.Script("j="+std::to_string(trial)+" setup(j)");
        w.NoMesh();
        w.Script("assign(j)");
        w.Created();
        if (trial%17==0) w.Script("info()");
        w.Script("change(j)");
        w.Sample();
        w.Script("info() info()");
        w.Methods();
        // The rally script publishes the last factory order on each UI beat.
        // Compare changing the destination before a draw with repeating a
        // changed destination twice between draws on an already sampled mesh.
        w.Script("M.SetStance(item,{49,36.015625,84})");
        w.RenderStance(126,49);
        w.Script("M.SetStance(item,{60,37.921875,87}) M.SetStance(item,{60,37.921875,87})");
        w.RenderStance(127,49);
        w.Script("M.SetStance(item,{61,38,87})");
        w.RenderStance(128,61);
        w.Script("M.Destroy(item) say(IsDestroyed(item)) M.Destroy(item)");
        std::printf("%s\n",w.Result().c_str());
        w.End();
    }
    return 0;
}
} // namespace uiworld
