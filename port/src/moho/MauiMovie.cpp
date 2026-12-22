#include "MauiMovie.h"
#include "CommandLine.h"
#include "PrimBatcher.h"
#include "gpg/Log.h"
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
struct MovieInfo final : gpg::RType {
    MovieInfo() {
        gpg::RTYPE_Register(&typeid(CMauiMovie),this,".?AVCMauiMovie@Moho@@");
    }
    void Init() override {
        mSize=sizeof(CMauiMovie);
        auto* base=gpg::RTYPE_Of<CMauiControl>();
        AddBase({base->GetName(),base,0});
        Finish();
    }
    const char* GetName() const override { return "CMauiMovie"; }
};
} // namespace

void CMauiMovie::RegisterReflection() {
    CMauiControl::RegisterReflection();
    static MovieInfo info;
}
gpg::RType* CMauiMovie::GetClass() const { return gpg::RTYPE_Of<CMauiMovie>(); }
gpg::RRef CMauiMovie::GetDerivedObjectRef() { return {this,GetClass()}; }

CMauiMovie::CMauiMovie(const LuaObject& table,CMauiControl* parent,MauiMovieHost* host)
    : CMauiControl(table,parent,"Movie"),mMovieWidth(table.State()),mMovieHeight(table.State()),mHost(host) {
    RegisterReflection();
    auto* L=table.State();
    table.Push();
    if (!mMovieWidth.Object().Push()) lua_pushnil(L);
    lua_setfield(L,-2,"MovieWidth");
    if (!mMovieHeight.Object().Push()) lua_pushnil(L);
    lua_setfield(L,-2,"MovieHeight");
    lua_pop(L,1);
}
CMauiMovie::~CMauiMovie()=default;

void CMauiMovie::Notify(const char* method,const LuaObject& arg) {
    std::vector<LuaObject> unused;
    Call(method,unused,arg);
}

bool CMauiMovie::Set(const char* name) {
    if (mHost && mHost->commandLine && mHost->commandLine->Find("/nomovie")) return false;
    mMovie=mHost && mHost->create?mHost->create():nullptr;
    if (!mMovie || !mMovie->Open(name,true,-1,-1)) {
        mMovie.reset();
        mPlaying=false;
        Notify("OnFinished");
        return false;
    }
    SetName(std::string("Movie filename = ")+name);
    mMovieWidth.Set(float(mMovie->Width()));
    mMovieHeight.Set(float(mMovie->Height()));
    return true;
}

void CMauiMovie::Play() {
    mPlaying=false;
    mNeedsFrameUpdate=true;
    if (mMovie) {
        mMovie->Play(0);
        mPlaying=true;
        mStopped=false;
    }
}
void CMauiMovie::Stop() {
    if (mMovie) {
        // The current image stays visible. OnFrame sends OnStopped.
        mStopped=true;
        mMovie->Stop();
    }
}
void CMauiMovie::Pause(bool value) {
    if (value) {
        if (mPlaying && !mStopped && mMovie) {
            mMovie->Pause(true);
            mPaused=true;
        }
    } else if (mPaused) {
        if (mMovie) mMovie->Pause(false);
        mPaused=false;
    }
    CMauiControl::Pause(value);
}

void CMauiMovie::OnFrame(float delta) {
    if (mPaused) return;
    if (mPlaying) {
        CMauiControl::OnFrame(delta);
        if (mStopped) {
            mNeedsFrameUpdate=false;
            Notify("OnStopped");
            return;
        }
        if (!mMovie) return;
        if (!mMovie->IsFinished()) {
            mMovie->Update(true);
            const auto& text=mMovie->Subtitle();
            if (mSubtitle!=text) {
                mSubtitle=text;
                auto* L=Table().State();
                lua_pushstring(L,text.c_str());
                LuaObject value(L,-1);
                lua_pop(L,1);
                Notify("OnSubtitle",value);
            }
            return;
        }
        if (mLoop) {
            mMovie->Restart();
            return;
        }
        mPlaying=false;
    }
    mNeedsFrameUpdate=false;
    Notify("OnFinished");
}

void CMauiMovie::Draw(PrimitiveBatch& batch,unsigned) {
    if (!mMovie || !mPlaying) return;
    const float l=mLeft.Get(),t=mTop.Get(),r=mRight.Get(),b=mBottom.Get();
    auto* render=dynamic_cast<PrimBatcher*>(&batch);
    for (unsigned i=0;i<3;++i) {
        auto sheet=mMovie->Plane(i);
        if (render) render->SetSheet(i,std::move(sheet));
    }
    if (render) render->Override("TYUVMovie",true);
    batch.DrawQuad({{l,t,0},mColor,{0,0}},{{r,t,0},mColor,{1,0}},
                   {{r,b,0},mColor,{1,1}},{{l,b,0},mColor,{0,1}});
    batch.Flush();
}

void CMauiMovie::Dump() {
    CMauiControl::Dump();
    gpg::LOG_Printf("CMauiMovie");
    gpg::LOG_Printf("Is Playing = %s",mPlaying?"true":"false");
}
} // namespace Moho
