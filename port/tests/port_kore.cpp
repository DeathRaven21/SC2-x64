#include "../src/moho/KoreArchive.h"
#include "kore_fixture.h"
#include <sstream>

namespace koretest {
using namespace Moho::Kore;
struct Native {
    State state;
    Value named;
    Value Boolean(bool b) { return Value::Integer(int(b)); }
    Value Number(float n) { return Value::Numeric(n); }
    Value Table(U a,U h) { return Value::Reference(Value::Table,state.NewTable(a,h)); }
    Value String(const std::string& s) { return Value::Reference(Value::String,state.Intern(s)); }
    void Names() {
        named=Table(0,0x80000000);
        state.Name(named,"_G.builtin");
    }
    Value Named() { return named; }
    static SmallTable& TableOf(Value v) {
        KEXPECT(v.tag==Value::Table && v.pointer);
        return *static_cast<SmallTable*>(v.pointer);
    }
    void Entry(Value table,Value key,Value value) { TableOf(table).entries.emplace_back(key,value); }
    void Meta(Value table,Value meta) { TableOf(table).metatable=&TableOf(meta); }
    void Push(Value v) { state.stack.push_back(v); }
    void Save(FILE* file) {
        gpg::BinaryWriteArchive a(std::shared_ptr<FILE>(file,[](FILE*){}));
        Moho::Kore::Save(a,state);
        KEXPECT(!a.mResets);
    }
    void Load(FILE* file) {
        gpg::BinaryReadArchive a(std::shared_ptr<FILE>(file,[](FILE*){}));
        Moho::Kore::Load(a,state);
    }
    void Validate() {
        auto text=ToString(state);
        Native fresh;
        fresh.Names();
        FromString(fresh.state,text);
        auto copy=ToString(fresh.state);
        std::fwrite(text.data(),1,text.size(),stdout);
        std::fwrite(copy.data(),1,copy.size(),stdout);
        if (scenario%5!=1) KEXPECT(copy==text);
        if (scenario%16<3) return;
        auto& stack=fresh.state.stack;
        KEXPECT(stack.size()==5 && stack[2].pointer==fresh.named.pointer);
        auto& root=TableOf(stack[0]);
        auto& child=TableOf(stack[1]);
        KEXPECT(root.entries[0].second.pointer==&child);
        KEXPECT(root.entries[3].second.pointer==&child);
        KEXPECT(child.entries[0].second.pointer==&root);
        KEXPECT(root.entries[4].first.pointer==stack[3].pointer);
        if (scenario&4) KEXPECT(root.metatable==fresh.named.pointer);
        if (scenario&8) KEXPECT(child.metatable==&root);
    }
};
} // namespace koretest

static void InvalidInput() {
    using namespace Moho::Kore;
    State s;
    s.stack.push_back(Value::Integer(1));
    const std::string k="{ -1 \"KoreObject\" 0 ";
    auto reject=[&](const std::string& bad) {
        bool error=false;
        try { FromString(s,bad); }
        catch (const std::exception&) { error=true; }
        KEXPECT(error && s.stack.size()==1 && s.stack[0].boolean==1);
    };
    reject("");
    reject(k+"1 0 }");
    reject(k+"4 N 0 }");
    reject(k+"5 N 1 }");
    reject(k+"5 N -1 \"lua_State\" 0 }");
    reject(k+"5 N -1 \"SmallTable\" 0 0 1 0 0 }");
    reject(k+"5 * 0 }");
    reject(k+"5 N -1 \"InternString\" 0 \"a\" } } { 0 0 }");
    reject(k+"4 N -1 \"InternString\" 0 \"a\" } } { 1 0 }");
    std::string deep=k+"5 N -1 \"SmallTable\" 0 0 1 2147483648 ";
    for (int i=0;i<300;++i) deep+="N 1 0 1 2147483648 ";
    reject(deep);
    // A failed type lookup in a plain reader clears its reserved pointer.
    auto in=std::make_shared<std::istringstream>("N -1 \"unknown\" 0 }");
    gpg::TextReadArchive reader(in);
    KEXPECT(reader.ReadPointer(nullptr)==&reader.mNull && reader.mPointers.empty());
}

int main(int argc,char** argv) {
    Moho::Kore::RegisterTypes();
    InvalidInput();
    return koretest::Run<koretest::Native>(argc,argv,"kore64.tmp");
}
