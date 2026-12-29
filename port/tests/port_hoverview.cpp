// The player, command services, snapshots and PC scenes are native. Use a
// compact catalog with stock texture IDs so no active simulation is needed.
#include "worldview_native.h"
#include "terrain_frame_native.h"
#include "../src/moho/Console.h"
#include "../src/moho/ConstructionTip.h"
#include "../src/moho/GameHud.h"
#include "../src/moho/HoverView.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/DoScript.h"
#include "../src/moho/UnitOverlay.h"
#include "../src/moho/UserFrame.h"
#include "gpg/PipelineState.h"

namespace hoverview {
using namespace terrainframe;
constexpr const char* catalog=R"lua(
RegisterUnitBlueprint{BlueprintId='uub0101',Categories={'STRUCTURE','FACTORY','SELECTABLE'}}
RegisterUnitBlueprint{BlueprintId='uul0101',Categories={'LAND','MOBILE','UIBASICSORTCATEGORY','SELECTABLE'}}
)lua";
struct Files {
    Files(const char* data,const char* effects) {
        DISK_SetFileSystem(DISK_CreateFileSystem({},"."));
        auto* fs=DISK_GetFileSystem();
        fs->AddSearchPath("lua.old","/",false);
        for (auto* name:{"ui.scd","fonts.scd","textures.scd","z_diff1.scd"}) {
            std::string path=std::string(data)+"/"+name;
            fs->AddSearchPath(path.c_str(),"/",false);
        }
        fs->AddSearchPath(effects,"/",false);
    }
    ~Files() { DISK_SetFileSystem({}); }
};
struct Images {
    ResourceManager manager;
    CD3DDeviceResources device;
    D3DResourceCalls Options() {
        D3DResourceCalls c;
        c.resources=&manager;
        c.read=DISK_CopyFile;
        return c;
    }
    Images():device(Options()) { device.RegisterTextureFactories(); manager.Initialize(); }
};

struct Client {
    worldselect::Native::Manager manager;
    CMarshaller send{manager};
    CSimDriver driver{send};
    UserCommandDB commands{0};
    SimConsoleContext view;
    UserOrderContext orders{driver,commands,view};

    explicit Client(RRuleGameRules& rules) {
        orders.rules=&rules;
        view.army=0;
    }
};

void Publish(UserFrameReceiver& frame,RRuleGameRules& rules) {
    auto& factory=*static_cast<RUnitBlueprint*>(rules.AtOrdinal(0));
    auto& product=*static_cast<RUnitBlueprint*>(rules.AtOrdinal(1));
    factory.mEconomy.mBuildable.mSet.Add(1);
    product.mDisplay.mDisplayName="Light Tank";
    product.mDescription="Direct Fire";
    product.mPhysics.mMotionType=RULEUMT_Land;
    product.mEconomy.mEnergyValue=380;
    product.mEconomy.mMassValue=75;
    product.mEconomy.mBuildTime=90;
    SimFrame f;
    f.mFocusArmy=0;
    f.mNewArmies.resize(1);
    f.mResearchDefinitions.resize(1);
    auto& a=f.mUpdates.mArmies.emplace_back();
    a.mEconomy.mValues[0]={200,100,0};
    a.mCategories[1].mHelper.mRules=&rules;
    a.mCategories[1].mSet.Add(1);
    for (unsigned i=0;i<2;++i) {
        EntId id{i+12};
        auto& item=f.mNewUnits.emplace_back();
        item.mEntity.mEntity=id;
        item.mEntity.mBlueprint=i?&product:&factory;
        auto& update=f.mUpdates.mUnits.emplace_back();
        update.mId=id;
        update.mUnknown458=8;
        auto& attrs=update.mData.mAttributes;
        attrs.mBlueprint=i?&product:&factory;
        attrs.mCategory.mHelper.mRules=&rules;
        attrs.mValues[14]=1;
        update.mData.mUnknown18=50;
        auto& entity=f.mUpdates.mEntities.emplace_back();
        entity.mId=id;
        entity.mData.mUnknown1C[0]=350;
        entity.mData.mUnknown1C[1]=500;
    }
    frame.Apply(f);
}

unsigned Difference(const Snapshot& a,const Snapshot& b) {
    unsigned changes=0;
    for (std::size_t i=0;i<a.size();++i) changes+=a[i]!=b[i];
    return changes;
}

void Test(RRuleGameRules& rules,const char* base) {
    Display display;
    auto& device=display.Open();
    ScriptState vm;
    auto* L=vm.Get();
    RegisterDoScript(L);
    Images textures;
    Library library;
    draw::UnitOverlay overlay(library);
    auto& batch=overlay.Primitives();
    Client client(rules);
    UserFrameReceiver frame(client.orders,256,256);
    Publish(frame,rules);
    auto* u=frame.FindUnit({13});
    auto* builder=frame.FindUnit({12});
    Require(u && builder && u->IsSelectable(&rules) && builder->IsSelectable(&rules),
            "Selectable snapshot units");
    auto& product=*u->mBlueprint->AsUnit();
    // Prices observed on PC after UEF construction and air research.
    // Include products just below a half as well as exact ties.
    auto checkCost=[&](float discount,float mass,float energy,const char* wantMass,
                       const char* wantEnergy) {
        auto& v=builder->mUnitVariable.mAttributes.mValues;
        auto& e=product.mEconomy;
        const float oldMass=e.mMassValue,oldEnergy=e.mEnergyValue;
        const float old21=v[21],old22=v[22];
        v[21]=v[22]=discount;
        e.mMassValue=mass;
        e.mEnergyValue=energy;
        const auto cost=ui::ConstructionTip::Describe(L,{builder},product,
                                                      {energy*discount,mass*discount,0});
        Require(cost.mass==wantMass && cost.energy==wantEnergy &&
                !cost.shortMass && !cost.shortEnergy,"Researched construction cost");
        e.mMassValue=oldMass;
        e.mEnergyValue=oldEnergy;
        v[21]=old21;
        v[22]=old22;
    };
    checkCost(.65f,100,250,"65","163");
    checkCost(.65f,70,100,"46","65");
    checkCost(.65f,450,1000,"293","650");
    checkCost(.65f,190,750,"123","487");
    checkCost(.90f,55,120,"50","108");
    checkCost(.90f,75,175,"68","158");
    ui::GameHud hud(textures.device);
    ui::HoverView boxes(L,client.orders,frame,hud);
    if (!hud.Load(L,width,height) || !boxes.Load(width,height))
        throw std::runtime_error(hud.Error()+" "+boxes.Error());
    auto refresh=[&]() {
        if (!hud.Update(client.orders,frame,false,0,.016f)) throw std::runtime_error(hud.Error());
    };
    auto render=[&](UserUnit* target,const ui::Element* over=nullptr,const char* save=nullptr,
                    bool focused=true) {
        int x=600,y=220;
        if (over) {
            auto q=over->rect;
            x=(q.x0+q.x1)/2; y=(q.y0+q.y1)/2;
        }
        device.SetViewport({0,0,width,height,0,1});
        device.Clear(true,false,false,0xff142038,1,0);
        device.BeginScene();
        if (!boxes.DrawUnitCard(batch,x,y,target,focused) || !hud.Draw(batch,over,nullptr,{}) ||
            !boxes.DrawTooltip(batch))
            throw std::runtime_error(hud.Error()+" "+boxes.Error());
        device.EndScene();
        device.GetPipelineState()->ClearTextures();
        Require(!IsWindowVisible(display.window),"Expected a hidden window");
        std::string path=save?std::string(base)+save:"";
        return Readback(device,device.GetHeadOutput(0).colors[0],save?path.c_str():nullptr);
    };
    refresh();
    auto blank=render(nullptr);
    const unsigned layouts[]={6,1,1,5,2,3,3,4};
    for (unsigned i=0;i<8;++i) {
        product.mGeneral.mExperienceTable=(i&1)?"default":"";
        u->mUnitVariable.mUnknown2C[1]=52;
        u->mUnitVariable.mUnknown2C[2]=i&2?125:0;
        u->mUnitVariable.mAttributes.mValues[12]=i&4?9.f:0.f;
        auto capture=render(u,nullptr,i==7?".unit.png":nullptr);
        auto count=Difference(capture,blank);
        std::printf("Hover %u group %d pixels %u\n",i,boxes.VisibleGroup(),count);
        Require(boxes.VisibleGroup()==int(layouts[i]) && count>1500,"Hover panel");
    }
    Require(boxes.Find("icon_g4")->visible && boxes.Find("label_health_g4")->style.text=="350/500" &&
            boxes.Find("label_shield_g4")->style.text=="52/125" &&
            boxes.Find("label_rank_g4")->style.text.find("50/")==0 &&
            boxes.Find("label_mass_g4")->style.text=="9.0","Unit labels");
    Require(render(nullptr)==blank,"Clearing world hover");
    u->mUnitVariable.mUnknown78[0]="Custom";
    client.view.army=1;
    render(u);
    Require(boxes.VisibleGroup()==6 && boxes.Find("health_g6")->visible &&
            boxes.Find("label_name_g6")->style.text=="Custom","Other army details");
    client.view.army=0;
    u->mUnitVariable.mUnknown78[0].clear();
    product.mDisplay.mHideHoverBox=true;
    Require(render(u)==blank,"Blueprint hides hover details");
    product.mDisplay.mHideHoverBox=false;
    client.view.selected.try_emplace(0,u);
    refresh();
    auto* thumb=hud.Groups().Slots()[0].control;
    Require(thumb && thumb->visible,"Selection slot");
    render(nullptr,thumb,".selection.png");
    Require(boxes.VisibleGroup()==6 && !boxes.Find("health_g6")->visible,"Thumbnail details");
    render(nullptr,thumb,nullptr,hud.KeepsWorldHover(thumb));
    Require(!boxes.VisibleGroup() && hud.Groups().Tooltip(),"Portrait keeps highlight without a card");
    client.view.selected.clear();
    client.view.selected.try_emplace(0,builder);
    refresh();
    auto* slot=hud.Production().Slots()[0].control;
    Require(slot && slot->visible,"Construction slot");
    auto tray=render(nullptr);
    auto tip=render(nullptr,slot,".build.png");
    auto count=Difference(tip,tray);
    std::printf("Construction pixels %u\n",count);
    Require(boxes.TipVisible() && count>1500,"Construction tooltip");
    auto* mass=boxes.Find("ttip_build_simple_mass");
    auto* energy=boxes.Find("ttip_build_simple_energy");
    Require(mass->style.text=="75" && energy->style.text=="380" &&
            mass->style.color==0xffffffffu && energy->style.color!=0xffffffffu &&
            boxes.Find("ttip_build_simple_time")->style.text=="01:30","Slot values");
    Console::Get().Execute("ui_showconstructionttip false");
    render(nullptr,slot);
    Require(!boxes.TipVisible(),"Construction tooltip preference");
    Console::Get().Execute("ui_showconstructionttip true");
    Require(render(nullptr,slot)==tip,"Reopening construction tooltip");
    SimFrame update;
    update.mFocusArmy=0;
    auto& a=update.mUpdates.mArmies.emplace_back();
    a.mEconomy.mValues[0]={420,65,0};
    a.mCategories[1].mHelper.mRules=&rules;
    a.mCategories[1].mSet.Add(1);
    frame.Apply(update);
    Require(client.orders.Selected().count(builder)==1,"Selected factory survives the budget frame");
    refresh();
    render(nullptr,hud.Production().Slots()[0].control);
    auto* army=client.orders.armies.at(frame.FocusArmy());
    std::printf("Hover refreshed visible %d hidden %d mass %.0f %s %08x energy %.0f %s %08x\n",
                boxes.TipVisible(),frame.UIHidden(),army->mEconomy.mValues[0].mMass,
                mass->style.text.c_str(),mass->style.color,army->mEconomy.mValues[0].mEnergy,
                energy->style.text.c_str(),energy->style.color);
    Require(boxes.TipVisible() && mass->style.color!=0xffffffffu &&
            energy->style.color==0xffffffffu,"Current army budget");
    render(nullptr);
    Require(!boxes.TipVisible(),"Clearing the build slot");
    library.Verify();
}
} // namespace hoverview

int main(int argc,char** argv) {
    if (argc!=4) return 2;
    std::setvbuf(stdout,nullptr,_IONBF,0);
    try {
        bindtest::Entities host;
        bindtest::EntitiesSession table(hoverview::catalog);
        table.Publish();
        hoverview::Files files(argv[1],argv[2]);
        hoverview::Test(*table.rules,argv[3]);
        std::puts("PC hover passed");
    } catch (const std::exception& e) {
        std::fprintf(stderr,"PC hover failed: %s\n",e.what());
        return 1;
    }
}
