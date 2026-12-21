#include "posevectors_fixture.h"
#include "../src/moho/AniPose.h"
#include "../src/moho/AnimControl.h"
#include "../src/moho/ScmResource.h"

namespace posevectors {
using namespace Moho;
using Shared=std::shared_ptr<AnimControl>;
struct Native {
    Native() {
        auto c=std::make_unique<AnimControl>();
        c.reset();
        c.reset();
    }
    void Skeleton() {
        auto mesh=RScmResource::Create("/mesh",gpg::CopyMemBuffer(file.data(),U(file.size())));
        Check(bool(mesh));
        CAniPose pose(1.f,mesh);
        auto& bones=mesh->Skeleton()->Bones();
        Check(!pose.SourceBone(-1) && !pose.SourceBone(int(bones.size())));
        U i=trial%U(bones.size());
        Check(pose.SourceBone(int(i))==&bones[i]);
        std::vector<CAniSkel::Bone> first(bones.size(),bones[i]),second(bones);
        std::fill(first.begin(),first.end(),bones.front());
        std::copy_backward(second.begin(),second.end(),first.end());
        auto& b=first[i];
        Quaternionf q=b.local.rotation;
        Words(&q,16);
        std::printf("%s ",b.name.c_str());
        Emit(b.parent);
        Words(&b.bind,28);
        std::vector<std::pair<const char*,int>> names;
        for (auto& x:bones) names.emplace_back(x.name.c_str(),x.parent);
        auto dest=names;
        std::fill(dest.begin(),dest.end(),names[i]);
        Check(dest.back()==names[i]);
        std::copy_backward(names.begin(),names.end(),dest.end());
        Check(dest==names);
        std::vector<int> ids;
        for (U j=0;j<Count();++j) {
            auto index=(j+trial)%(j+1);
            auto it=ids.insert(ids.begin()+index,int(Message(j)));
            Check(it==ids.begin()+index);
        }
        for (int id:ids) Emit(id);
    }

    static Shared Make(Shared*,const Shared& c,U) { return c; }
    static SAnimInterp Make(SAnimInterp*,const Shared& c,U i) {
        return {{float(i),-float(i)},{.25f,.75f},c,int(Message(i))};
    }
    static SUserThreadAnim Make(SUserThreadAnim*,const Shared& c,U i) {
        return {float(i),.625f,float(trial),c,int(Message(i))};
    }
    static CAniPoseBone Make(CAniPoseBone*,const Shared&,U i) {
        CAniPoseBone b;
        b.mIndex=int(Message(i));
        b.mFlags=uint8_t(i);
        b.mLocal.position.x=float(i);
        return b;
    }
    static U Code(const Shared& c) { return U(c->mId); }
    static U Code(const SAnimInterp& i) { return U(i.mId); }
    static U Code(const SUserThreadAnim& i) { return U(i.mId); }
    static U Code(const CAniPoseBone& b) { return U(b.mIndex); }

    template<class T> void Items() {
        auto c=std::make_shared<AnimControl>();
        c->mId=int(Message(33));
        {
            std::vector<T> source;
            source.reserve(Count()+5);
            auto push=[&](U i,U offset) {
                auto it=source.insert(source.begin()+offset,Make(static_cast<T*>(nullptr),c,i));
                Check(it==source.begin()+offset);
            };
            for (U j=0;j<Count();++j) push(j,j);
            push(25,0);
            push(30,Count()/2);
            std::vector<T> copy(source),other;
            copy.swap(other);
            copy.swap(copy);
            Check(copy.empty());
            other.swap(copy);
            std::vector<T> range(copy.begin(),copy.end());
            std::copy(source.begin(),source.end(),range.begin());
            for (unsigned i=0;i<range.size();++i) {
                Check(Code(range[i])==Code(source[i]));
                Emit(Code(range[i]));
            }
            Emit(U(c.use_count()));
        }
        Check(c.use_count()==1);
    }
    void Vector(U kind) {
        if (!kind) Items<Shared>();
        if (kind==1) Items<SAnimInterp>();
        if (kind==2) Items<SUserThreadAnim>();
        if (kind==3) Items<CAniPoseBone>();
    }
};
} // namespace posevectors
int main(int argc,char** argv) {
    return posevectors::Run<posevectors::Native>(argc,argv);
}
