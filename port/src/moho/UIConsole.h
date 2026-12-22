#pragma once
#include "ConsoleVariables.h"
#include <memory>
#include <vector>

namespace Moho {
struct SimConsoleContext;
struct ResourceFactoryHost;
class CMauiFrame;
class Sim;
class UserEntity;
class UserMesh;

bool ShowEscapeDialog(lua_State*);                                             // 0xa3b710
bool UpdateDisconnectDialog(lua_State*);                                       // 0xa3b880

class UIConsole {
public:
    UIConsole(Console&,SimConsoleContext&);
    static UIConsole& Get();

    // The UI owner supplies its current head slots and pointer dispatcher.
    std::vector<std::shared_ptr<CMauiFrame>> frames;                            // controller +0x08
    std::function<void()> dumpUnderCursor;                                     // controller +0x60
    int state=0;                                                               // 0x18ca5cc
    // Bind the local simulation and its player view only while both exist.
    // Simulation-side debug commands resolve the live selection here.
    using MeshLookup=std::function<UserMesh*(const UserEntity&)>;
    class Session {
        friend class UIConsole;
    public:
        Session(UIConsole&,Sim&,SimConsoleContext&,MeshLookup);
        ~Session();
        Session(const Session&)=delete;
        Session& operator=(const Session&)=delete;
    private:
        UIConsole& owner;
        Sim& sim;
        SimConsoleContext& view;
        MeshLookup lookupMesh;                                                // user entity +0x2c
    public:
        ResourceFactoryHost* resources=nullptr;                                // optional lower LOD source
    };
    UserMesh* LookupMesh(const SimConsoleContext& view,const UserEntity& entity) const {
        return mSession && &mSession->view==&view && mSession->lookupMesh
               ? mSession->lookupMesh(entity) : nullptr;
    }
    float scaleStep=.01f;                                                      // 0x15267e4
    void AdjustUnitScale(Sim&,float delta);                                    // 0xa34d20
private:
    void ShowArmyStats(const ConsoleArgs&);
    void Rename(const ConsoleArgs&,bool dialog);
    void ApplyCostumeSet(const ConsoleArgs&);
    void SetTextureSetByName(const ConsoleArgs&);
    void SetMeshVisible(const ConsoleArgs&);
    void DumpSkeletonInfo();
    Session* mSession=nullptr;
    SimConsoleContext& mView;
    CConFunc mSetSkin,mRotateSkin,mRotateLayout,mQuit,mEscape,mToggle,mSecond,mFocus,mStats,mArmyStats,mLua;
    CConFunc mRename,mShowRename,mDump,mDumpAt;
    TConVar<float> mScaleStep;
    CConFunc mCostume,mPause,mTexture,mVisibility,mSkeleton;
};
} // namespace Moho
