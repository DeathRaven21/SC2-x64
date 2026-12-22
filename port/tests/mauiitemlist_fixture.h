#pragma once
#include "maui_host.h"

namespace mauitest {
inline constexpr char listScript[]=R"(
result=''
local c,f=moho.control_methods,moho.item_list_methods
assert(f[1]==c)
list={}
function list:OnInit() emit('I'..c.GetName(self)) end
function list:OnDestroy() emit('D') end
function list:HandleEvent(e)
    if intercept then emit('X') return true end
    return false
end
function list:OnClick(n,e) emit('C'..n..e.Type) end
function list:OnDoubleClick(n,e) emit('D'..n..e.Type) end
function list:OnMouseoverItem(n) emit('M'..n) end
function list:OnKeySelect(n) emit('K'..n) end
assert(InternalCreateItemList(list,view)==list)
assert(c.GetParent(list)==view)
local function mod(n) return math.mod(index,n) end
local a=list
assert(f.GetItemCount(a)==0 and f.Empty(a) and f.GetSelection(a)==-1)
if mod(4)~=0 then
    local fonts={'Arial','Times New Roman','Courier New'}
    assert(f.SetNewFont(a,fonts[mod(3)+1],11.5+mod(15))==a)
end
local colors={'ff0088','Red','darkslategray','FF770011','badxyz',true,123456,''}
if mod(4)==1 then
    assert(f.SetNewColors(a,colors[mod(8)+1],nil,'Blue',false,nil,'778899')==a)
elseif mod(4)==2 then
    assert(f.SetNewColors(a,'darkslategray',colors[mod(7)+1],nil,nil,nil,nil)==a)
elseif mod(4)==3 then
    assert(f.SetNewColors(a,nil,nil,nil,nil,nil,nil)==a)
end
f.SetMaxExternalLeading(a,mod(9)*.375-1.25)
f.ShowMouseoverItem(a,mod(3)~=0)
f.ShowSelection(a,mod(5)~=0)
local row=f.GetRowHeight(a)
emit('R'..row..':'..f.GetStringAdvance(a,'AV tabs'))
box(a,-7.25,12.75,mod(131)*.875,mod(14)*row*.5-1.5,1)
local n=mod(23)
for i=0,n-1 do
    local s='Row '..i
    if math.mod(i,4)==1 then s='Longer sample '..i..' string' end
    if math.mod(i,5)==2 then s='AV'..string.char(195,169) end
    if math.mod(i,8)==3 then s='zero'..string.char(0)..'suffix' end
    assert(f.AddItem(a,s)==a)
end
assert(f.GetItemCount(a)==n and f.Empty(a)==(n==0))
assert(f.ModifyItem(a,-2)==a)
if n>0 then
    assert(f.ModifyItem(a,mod(n)+.125,'replacement')==a)
    if mod(13)==2 then assert(f.ModifyItem(a,0,123)==a) end
    emit('h'..f.GetItem(a,0)..':'..f.GetItem(a,mod(n)))
    assert(f.GetItem(a,2^32)==f.GetItem(a,0))
    assert(f.GetItem(a,1e30)==f.GetItem(a,0))
end
assert(f.SetSelection(a,mod(n+3))==a)
assert(f.SetSelection(a,-1)==a)
emit('s'..f.GetSelection(a))
assert(f.DeleteItem(a,mod(n+2))==a)
assert(f.DeleteItem(a,-2)==a)
emit('s'..f.GetSelection(a))
f.ScrollToBottom(a)
emit('b'..f.GetTopRowIndex(a))
if mod(2)==0 then f.ScrollToTop(a) end
f.ShowItem(a,mod(11)-1)
emit('t'..f.GetTopRowIndex(a)..tostring(f.NeedsScrollBar(a)))
intercept=mod(17)==9
)";
inline constexpr char clearScript[]=R"(
local f=moho.item_list_methods
assert(f.DeleteAllItems(list)==list)
emit('z'..f.GetTopRowIndex(list)..':'..f.GetSelection(list))
assert(f.Empty(list) and not f.NeedsScrollBar(list))
moho.control_methods.Destroy(list)
)";
template<class Host> int ListCases(int argc,char** argv) {
    U n=argc>1?std::atoi(argv[1]):512;
    Host host;
    host.Run(frameSetup);
    host.Open(1);
    host.Run("manual={}");
    host.Direct();
    for (U i=0;i<n;++i) {
        char init[64];
        std::snprintf(init,sizeof init,"index=%u",i);
        host.Run(init);
        host.Run(listScript);
        host.BindChild();
        geometry={};
        host.Snapshot();
        float row=host.Row();
        for (U j=0;j<16;++j) {
            float dy=((int(j)-3)*.5f)*row;
            geometry.Word(host.Hit(12.75f+dy));
            geometry.Word(host.Hit(12.75f+dy-.25f));
        }
        host.Draw(i);
        host.Log();
        host.Scroll(i&1,2,(int(i%17)-3)*.5f);
        host.Scroll(i&1,0,(int(i%21)-10)*.25f);
        host.Scroll(i&1,1,(int(i%15)-7)*.375f);
        host.Snapshot();
        constexpr U keys[]{312,313,314,315,316,317,318,319,368,369,0,65};
        for (U j=0;j<12;++j) {
            float y=12.75f+row*((i*3+j)%8)*.5f;
            U key=keys[(i+j)%12];
            constexpr U types[]{8,1,1,5,6,1,4,10,9,11,11,11};
            U type=types[j];
            geometry.Word(host.Event(type,key,int(i%3)-1,y));
            host.Snapshot();
            if (j==2 || j==11) host.Draw(i);
        }
        host.Run(clearScript);
        host.Update(.125f);
        std::printf("%u %u %u %08x %s\n",i,geometry.solids,geometry.count,geometry.h,host.Result().c_str());
    }
    host.End();
    return 0;
}
} // namespace mauitest
