#pragma once
#include "maui_host.h"

namespace mauitest {
inline constexpr char start[]=R"(
f=moho.control_methods
function view(tag)
    return {tag=tag,
        OnDestroy=function(self) emit(self.tag..'D') end,
        OnHide=function(self,value) emit(self.tag..(value and 'H' or 'S')) end,
        OnKeyboardFocusChange=function(self) emit(self.tag..'K') end,
        HandleEvent=function(self,e)
            emit(self.tag..e.Type..(e.Control and e.Control.tag or '-'))
            assert(e.MouseX==-1 and e.MouseY==-1)
            return self==c
        end,
        HandleRepeaterEvent=function(self,e) emit(self.tag..'R') end,
        HandleRepeaterMigration=function(self,b) emit(self.tag..'M'..b.tag) end}
end
a=view('a')
b=view('b')
c=view('c')
d=view('d')
)";
inline constexpr char exercise[]=R"(
function expect(test) emit(test and '1' or '0') end
function check(method) expect(f[method]~=nil) end
function visit(obj) emit(obj.tag) end
box(a,0,0,80,40,10)
box(b,-1.5,2,21,19,0)
box(c,6,7,24,14,3)
box(d,11,12,9,9,5)
expect(f.GetRootFrame(d)==a)
expect(f.GetParent(a)==nil)
expect(f.GetParent(d)==b)
expect(f.SetParent(d,c)==d)
expect(f.GetParent(d)==c)
expect(f.SetName(d,'a long name for an adopted child')==d)
expect(f.GetName(d)=='a long name for an adopted child')
expect(f.SetRenderPass(c,-2.5)==c and f.GetRenderPass(c)==-2)
expect(f.SetNeedsFrameUpdate(b,true)==nil)
expect(f.NeedsFrameUpdate(b) and not f.NeedsFrameUpdate(c))
expect(f.DisableHitTest(c,true)==nil)
expect(f.IsHitTestDisabled(d))
f.EnableHitTest(c)
expect(f.IsHitTestDisabled(d))
f.EnableHitTest(c,true)
expect(not f.IsHitTestDisabled(d))
expect(f.Hide(c)==nil and f.IsHidden(d))
expect(f.Show(c)==nil and not f.IsHidden(d))
f.SetHidden(c,hide)
expect(f.IsHidden(d)==hide)
expect(f.HitTest(c,x,y))
expect(f.ApplyFunction(a,visit)==nil)
expect(f.Dump(b)==b)
expect(f.GetCurrentFocusControl(a)==nil)
expect(f.AcquireKeyboardFocus(a,hide)==a)
expect(f.GetCurrentFocusControl(c)==a)
expect(f.AcquireKeyboardFocus(b,true)==b)
expect(f.AbandonKeyboardFocus(b)==b)
expect(f.GetCurrentFocusControl()==nil)
expect(f.SetUsingRepeater(b,true)==nil)
f.SetUsingRepeater(c,true)
expect(f.TakeJoystickFocus(b)==b)
expect(GetJoystickFocus()==b)
expect(f.HasJoystickFocus(b))
expect(f.TakeJoystickFocus(c)==c)
expect(f.TakeJoystickFocus(c)==c)
expect(f.HasJoystickFocus(c))
expect(not f.HasJoystickFocus(b))
expect(GetJoystickFocus()==c)
)";
inline constexpr char finish[]=R"(
expect(f.ClearChildren(c)==c)
expect(f.GetParent(d)==nil)
expect(f.Destroy(b)==b)
expect(f.GetParent(b)==nil)
)";
template<class Driver> int Cases(int argc,char** argv) {
    U count=argc>1?U(std::atoi(argv[1])):512;
    for (U n=0;n<count;++n) {
        Driver d;
        d.Run(start);
        d.Build();
        char text[200];
        std::snprintf(text,sizeof(text),"x=%d y=%d hide=%s value=%d/32 angle=%d/8",
            int(n%35),int(n*7%24),n&1?"true":"false",int(n%64)-8,int(n*173%10001)-5000);
        d.Run(text);
        std::printf("%u",n);
        d.Run(exercise);
        static constexpr const char* extra[]{"",",nil",",true",",false",",0",",1"};
        std::snprintf(text,sizeof(text),
            "expect(f.SetAlpha(a,value%s)==a) expect(f.SetFadeAlpha(a,0.3%s)==a)",
            extra[n%6],extra[n/6%6]);
        d.Run(text);
        static constexpr const char* pivot[]{"",",10",",4.5,-2.75",",8,9,10"};
        std::snprintf(text,sizeof(text),"expect(f.SetRotation(b,angle%s)==b)",pivot[n/36%4]);
        d.Run(text);
        d.Run("expect(f.GetAlpha(c)==value) expect(f.GetFadeAlpha(c)==0.3) "
              "expect(f.GetRotationAngle(b)>0)");
        d.Trace();
        d.Run(finish);
        d.Collect();
        d.Run("f.SetNeedsFrameUpdate(d,true) expect(f.Destroy(d)==d)");
        std::printf(" %s\n",d.Result().c_str());
    }
    return 0;
}
} // namespace mauitest
