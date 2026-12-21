#include "attackrecipient_fixture.h"
#include "../src/moho/AiAttacker.h"
#include "../src/moho/AttackerTypes.h"

namespace attackrecipient {
using namespace Moho;
using namespace gpg;
using Base=Listener<EAiAttackerEvent>;
using Type=RListenerRType<EAiAttackerEvent>;
struct Entry : Base {
    void OnEvent(EAiAttackerEvent) override { std::abort(); }
};
struct Native {
    Entry output[slots],input[slots];
    static void Init() {
        ATTACKER_RegisterTypes();
        SER_RunHelpers();
        RTYPE_Register(&typeid(Entry),RTYPE_Of<Base>());
    }
    static void Finish() {}
    void Save(FILE* f,U i) {
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        for (auto& e:output) a.PreRegisterOwned(REF_Make(static_cast<Base*>(&e)));
        RRef owner{};
        for (U j=0;j<=i%35;++j)
            Check(&Type::WriteReference(a,Pick(output,i,j),&owner)==&a);
    }
    void Load(FILE* f,U i) {
        BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        for (auto& e:input) a.PreRegister(REF_Make(static_cast<Base*>(&e)));
        RRef owner{};
        Base* out=output;
        for (U j=0;j<=i%35;++j) {
            Check(&Type::ReadReference(a,out,&owner)==&a);
            Check(out==Pick(input,i,j));
        }
        for (auto& e:input) Check(!e.Subscribed());
    }
};
} // namespace attackrecipient

int main(int argc,char** argv) {
    return cmdactionser::Cases<attackrecipient::Native>(argc,argv,"attackrecipient64.tmp");
}
