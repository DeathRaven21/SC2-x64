#include "../src/moho/EmitterWindow.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UserEntity.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/EffectBlueprint.h"
#include "gpg/MemBufferStream.h"
#include "../src/moho/EmitterConsole.h"
#include "../src/moho/SimConsoleCommands.h"
#include "gpg/Log.h"
#include "emitterwindow_fixture.h"

namespace emitterwindow {
using namespace Moho;
struct Export final : gpg::MemBufferStream {
    Export() : gpg::MemBufferStream(16) {}
    ~Export() override { Saved(std::string(mWriteStart,mWritePos)); }
};

struct Driver final : EmitterConsoleHost,IEffectManager,RRuleGameRules,gpg::LogTarget {
    void OnMessage(int category,const std::string& text,const std::vector<std::string>&,int) override {
        Check(category==1);Log(text.c_str());
    }
    std::vector<std::string> List(const char* root,const char* mask,bool recurse) override {
        Catalog(root,mask,recurse);
        std::vector<std::string> files;
        for (U i=0;i<t.Count();++i) files.emplace_back(t.Blueprint(i));
        return files;
    }
    void ShowEmitter(std::unique_ptr<WEmitterWx> window,bool show) override {
        Check(show);Event('V');editor=std::move(window);
    }
    struct Blueprint final : REmitterBlueprint {
        const Trial* t=nullptr;
        RTrailBlueprint trail;
        RBeamBlueprint beam;
        REmitterBlueprint* AsEmitter() override { return t->Kind('E')?this:nullptr; }
        RTrailBlueprint* AsTrail() override { return t->Kind('T')?&trail:nullptr; }
        RBeamBlueprint* AsBeam() override { return t->Kind('B')?&beam:nullptr; }
    } bp;
    int NextBlueprintOrdinal() override { return 0; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    REffectBlueprint* FindEffect(const RResId& id) override {
        return t.Lookup(id.mName.c_str())?&bp:nullptr;
    }
    bool SelectFile(Handle h,const wchar_t* title,const std::wstring& dir,
                    const wchar_t* mask,int style,FileSelection& out) override {
        Check(h==1);
        out={t.directory,t.path,t.file};
        return t.Dialog(title,dir.c_str(),mask,style);
    }
    void Message(Handle h,const wchar_t* text,const wchar_t* caption,int style) override {
        Check(h==1);Popup(text,caption,style);
    }
    void SetTitle(Handle h,const wchar_t* value) override { Check(h==1);Title(value); }
    void FloatControl(U value,U mask) override { emitterwindow::FloatControl(value,mask); }
    std::string Resolve(const char* name) override { return ResolvePath(name); }
    std::string ToVirtual(const char* path) override { return VirtualPath(path); }
    std::unique_ptr<gpg::Stream> OpenWrite(const char* path) override {
        if (!Open(path)) return {};
        return std::make_unique<Export>();
    }
    U last=0,curveSlot=0;
    std::array<std::wstring,1024> strings;
    std::array<int,1024> values{};
    const Trial& t;
    struct Effect final : IEffect {
        const Trial* t=nullptr;
        void SetParameter(U i,float value) override { emitterwindow::Parameter(i,value); }
        std::string names[3]{"preview.dds","ramp.dds",""};
        SEfxCurve input;
        Effect() { input.mMaximum.x=1;input.Insert({.5f,1,.125f}); }
        const std::string* TextureName(U i) const override { return names+i; }
        SEfxCurve* Curve(U) override { return &input; }
        float Parameter(U i) const override { return i==3?t->Tick():i==5?8:1; }
        void SetTexture(U i,const char* value) override { emitterwindow::Texture(i,value); }
        void SetCurve(U i,const SEfxCurve& c) override {
            emitterpreview::Curve(i,U(c.mKeys.size()),c.mMaximum.x);
            for (auto q:c.mKeys) Show({q.x,q.y,q.z});
        }
    } effect,loaded;
    Sim sim;
    EntityDB entities;
    Unit unit;
    Entity other;
    UserEntity user;
    ManagedWindows windows;
    std::unique_ptr<WEmitterWx> editor;

    static void Setup() {
        for (auto name:{"EFX_CreateEmitterWindow","EFX_SaveTrimmedEmitters"}) {
            auto* command=Console::Get().Find(name);
            Check(command);CommandInfo(command->Name(),command->Help());
        }
        for (auto entry:WEmitterWx::EventTable())
            Binding(entry.first,entry.last,U(entry.event),U(entry.action));
        std::puts("");
    }
    static void Finish() {}
    explicit Driver(const Trial& trial) : t(trial) {
        bp.mBlueprintId.mName=t.Id();
        bp.t=loaded.t=effect.t=&t;
        sim.mRules=this;
        sim.mEffects=this;
        sim.mEntities=&entities;
        user.mId.value=19;
        if (t.found) {
            Entity& entity=t.unit?static_cast<Entity&>(unit):other;
            entity.mConstant.mEntity=user.mId;
            Check(entities.Index(entity));
        }
        gpg::Vector3 pos{t.position[0],t.position[1],t.position[2]};
        if (!t.Mode()) {
            editor=std::make_unique<WEmitterWx>(windows,*this,pos,t.selected?&user:nullptr,t.bone);
            return;
        }
        auto& context=SimConsoleCommands::Get().context;
        context.cursor=pos;
        if (t.selected || t.Stale()) context.selected.try_emplace(19,t.selected?&user:nullptr);
        EmitterConsole::Get().Attach(windows,*this);
        ConsoleArgs args{t.Mode()==1?"EFX_CreateEmitterWindow":"EFX_SaveTrimmedEmitters"};
        if (t.bone) args.emplace_back(t.bone);
        gpg::GetLogBuffer()->AddTarget(this);
        Console::Get().Find(args[0].c_str())->Execute(args);
        gpg::GetLogBuffer()->RemoveTarget(this);
        EmitterConsole::Get().Detach();
        Check(context.selected.size()==U(t.selected) && editor);
        context.selected.clear();
    }
    ~Driver() override {
        editor.reset();
        if (t.found) entities.Unindex(t.unit?static_cast<Entity&>(unit):other);
    }
    void Command(int id) { editor->Dispatch(WEmitterWx::Action::Menu,id); }
    void RecordAll() {
        auto& p=editor->Preview();
        Check(p.mPanels.size()==27 && p.mBone==t.ExpectedBone());
        for (auto& panel:p.mPanels) {
            auto& e=panel->Editor();
            auto key=e.mCurve.mKeys[0];
            Record(U(e.mCurve.mKeys.size()),e.Label().c_str(),e.Name().c_str(),e.mMinimum.y,
                   e.mMaximum.y,e.mMaximum.x,{key.x,key.y,key.z});
        }
        if (t.k%5==2) p.mEffect.Set(nullptr);
    }
    void CreateManaged(WWinManagedWindow&,bool frame,int id,const wchar_t* title,
                       WindowPoint p,WindowSize s,unsigned style,const wchar_t* name) override {
        Check(frame);Window(++last,title,id,p.x,p.y,s.width,s.height,style,name);
    }
    void QueueDestroy(WWinManagedWindow&) override { std::abort(); }
    void DestroyManaged(WWinManagedWindow&) override { Event('D'); }
    Handle FrameWindow(WEmitterWx&) override { return 1; }
    Sim& AcquireSim() override { Event('A');return sim; }
    void ReleaseSim() override { Event('R'); }
    IEffect* CreateAtPosition(const gpg::Vector3& p,const char* name,int army,bool flag) override {
        if (name) std::printf(" n[%s]",name);
        float point[]{p.x,p.y,p.z};
        return t.Create(army,flag,0,point)?(name?&loaded:&effect):nullptr;
    }
    IEffect* CreateAttached(Entity& e,int bone,const char* name,int army,bool flag) override {
        Check(&e==static_cast<Entity*>(&unit));
        if (name) std::printf(" n[%s]",name);
        return t.Create(army,flag,bone,nullptr)?(name?&loaded:&effect):nullptr;
    }
    IEffect* CreateDetached(Entity&,int,const char*,int,bool) override { std::abort(); }
    void Destroy(IEffect& e) override { Check(&e==&effect || &e==&loaded);Event(&e==&effect?'X':'Y'); }
    std::wstring GetText(Handle h) override { return strings[h]; }
    int GetSelection(Handle h) override { return values[h]; }
    bool MenuChecked(Handle,int id) override { return values[U(id)]!=0; }
    bool GetCheckBox(Handle h) override { return values[h]!=0; }
    int GetSlider(Handle h) override { return values[h]; }
    void SetSlider(Handle,int value) override { Slider(value); }
    void SetSliderRange(Handle,int low,int high) override { Range(low,high); }
    void CheckMenu(Handle h,int id,bool v) override {
        emitterpreview::CheckedItem(U(h),id,v);values[U(id)]=v;
    }
    Handle CreateMenu(int style) override { Sizer(++last,style);return last; }
    void AppendItem(Handle h,int id,const wchar_t* text,bool checked) override {
        Widget(U(h),0,id,text,nullptr,checked);
    }
    void AppendSeparator(Handle h) override { std::printf(" -%u",U(h)); }
    void SetAccelerators(Handle h,const std::array<Accelerator,7>& items) override {
        Check(h==1);
        for (auto item:items) emitterwindow::Accelerator(item.flags,item.key,item.id);
    }
    Handle CreateMenuBar() override { Sizer(++last,-1);return last; }
    void AppendMenu(Handle h,Handle item,const wchar_t* name) override { Widget(U(h),U(item),-1,name); }
    void SetMenuBar(Handle h,Handle item) override { Add('M',U(h),U(item),0,0,0); }
    WindowSize GetSize(Handle h) override { return {t.Width(U(h)),t.Height(U(h))}; }
    void SetSize(Handle h,WindowRect r,int flags) override {
        Check(r.x==-1 && r.y==-1);Add('N',U(h),0,r.width,flags,r.height);
    }
    Handle CreateCombo(Handle h,int id,const wchar_t* text,int style,const wchar_t* name) override {
        return CreateLabel(h,id,text,style,name);
    }
    void AppendChoice(Handle h,const wchar_t* text) override { Set(U(h),text); }
    void SetSelection(Handle h,int item) override { values[h]=item;emitterpreview::Choice(U(h),item); }
    Handle CreateCheckBox(Handle h,int id,const wchar_t* text,int style,const wchar_t* name) override {
        return CreateLabel(h,id,text,style,name);
    }
    void SetCheckBox(Handle h,bool item) override { SetSelection(h,item); }
    void SetLabelColour(Handle h,const wchar_t* colour) override { Set(U(h),colour); }
    Handle CreateSlider(Handle h,int id,int v,int lo,int hi,int style,const wchar_t* name) override {
        Widget(++last,U(h),id,name,nullptr,style);Slider(v);Range(lo,hi);
        return last;
    }
    Handle CreateNotebook(Handle h,int id,int style,const wchar_t* name) override {
        Widget(++last,U(h),id,name,nullptr,style);
        return last;
    }
    Handle CreateNotebookSizer(Handle h) override { Sizer(++last,int(h));return last; }
    Handle CreatePage(Handle h,const wchar_t* name) override {
        Widget(++last,U(h),-1,name);return last;
    }
    void AddPage(Handle h,Handle p,const wchar_t* text,bool select,int image) override {
        Widget(U(h),U(p),image,text,nullptr,select);
    }
    void SetLabel(Handle h,const wchar_t* value) override { Set(U(h),value); }
    Handle CreateCurvePanel(WCurveEditorPanel&,Handle parent,const wchar_t* name) override {
        Widget(++last,U(parent),-1,name);
        return last;
    }
    void DestroyCurvePanel(Handle h) override { std::printf(" D%u",U(h)); }
    void CreateCurve(WCurveEditor&,Handle parent,int id,const wchar_t* name) override {
        Widget(++last,U(parent),id,name);curveSlot=last;
    }
    Handle CurveWindow(WCurveEditor&) override { return curveSlot; }
    void ShowCurve(WCurveEditor&) override { Event('S'); }
    void CaptureCurveMouse(WCurveEditor&,bool) override { std::abort(); }
    void CurveChanged(WCurveEditor&,int id) override { Changed(id); }
    void RefreshCurve(WCurveEditor&) override { Event('F'); }
    void DestroyCurve(WCurveEditor&) override { Event('X'); }
    Handle CreateLabel(Handle parent,int id,const wchar_t* text,int style,const wchar_t* name) override {
        Widget(++last,U(parent),id,name,text,style);
        return last;
    }
    Handle CreateText(Handle parent,int id,const wchar_t* text,int style,const wchar_t* name) override {
        Widget(++last,U(parent),id,name,text,style);
        strings[last]=text;
        return last;
    }
    void SetText(Handle h,const wchar_t* v) override { strings[h]=v;Set(U(h),v); }
    Handle CreateBoxSizer(int orientation) override { Sizer(++last,orientation);return last; }
    void AddSizer(Handle h,Handle c,int p,int f,int b) override { Add('Z',U(h),U(c),p,f,b); }
    void AddWindow(Handle h,Handle c,int p,int f,int b) override { Add('W',U(h),U(c),p,f,b); }
    void AddSpacer(Handle h,WindowSize s,int p,int f,int b) override {
        Add('P',U(h),U(s.width*1000+s.height),p,f,b);
    }
    void SetSizer(Handle h,Handle s,bool old) override { Add('A',U(h),U(s),old,0,0); }
    void SetAutoLayout(Handle h,bool value) override { Check(h && value); }

};
} // namespace emitterwindow
int main(int argc,char** argv) { return emitterwindow::Cases<emitterwindow::Driver>(argc,argv); }
