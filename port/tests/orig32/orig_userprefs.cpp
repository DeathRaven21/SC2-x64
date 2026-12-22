#include "blueprint.h"
#include "../userprefs_fixture.h"
namespace prefstest {
using bvser32::Word;
struct Text : reftest::Text {
    Text()=default;
    explicit Text(const std::string& s) { assign(s.c_str(),s.size()); }
    std::string Read() const { return {reftest::Data(*this),size}; }
};
struct List32 {
    U items[3]{};
    explicit List32(const Strings& values) {
        Call(0x4ea3c0,{0,0,0,0,P(items)});
        for (auto& s:values) {
            Text name(s);
            Call(0x4ea420,{P(&name)},{P(items)});
        }
    }
    List32()=default; // caller constructs a returned list
    ~List32() { Call(0x4eaf30,{0,0,0,0,P(items)}); }
    Strings Read() const {
        Strings values;
        U head=items[1];
        for (U node=Word(head);node!=head;node=Word(node)) {
            const auto& text=*reinterpret_cast<const reftest::Text*>(node+8);
            values.emplace_back(reftest::Data(text),text.size);
        }
        Check(values.size()==items[2]);
        return values;
    }
};
struct Original {
    U data[29]{},base=P(data);
    bool direct;
    explicit Original(U n) : direct(n%2) {
        Check(Call(0xac7f90,{},{base})==base && !data[28]);
    }
    ~Original() {
        if (direct) Call(0xac8020,{0,base});
        else Call(0xac9ae0,{0,base},{0});
        Call(0xac7f80,{0,base});
        Check(data[0]==0x13a12e4);
    }
    void Verify() {
        Check(Call(0xac80f0,{0,base})==base+4 && !data[6]);
        Check(Call(0xac8100,{0,base})==base+32 && !data[13]);
        U copy[5]{};
        Check(Call(0xac8e50,{0,base},{P(copy)})==P(copy));
        Check(copy[0]==base+60 && copy[1]==5 && copy[2]==data[25]);
        blueprint32::Release(copy);
        Check(!Call(0x41f670,{},{data[22]}));
    }
    bool Boolean(const std::string& k,bool d) {
        return Call(0xac8110,{0,base},{PName(k),d})&255;
    }
    int Integer(const std::string& k,int d) {
        return int(Call(0xac81f0,{0,base},{PName(k),U(d)}));
    }
    float Number(const std::string& k,float d) {
        return float(CallF(0xac82d0,{0,base},{PName(k),Bits(d)}));
    }
    U Hex(const std::string& k,U d) { return Call(0xac83b0,{0,base},{PName(k),d}); }
    std::string TextValue(const std::string& k,const std::string& d) {
        prefstest::Text out,def(d);
        Check(Call(0xac8570,{0,base},{P(&out),PName(k),P(&def)})==P(&out));
        return out.Read();
    }
    std::string Text(const std::string& k,const std::string& d) { return TextValue(k,d); }
    Strings List(const std::string& k,const Strings& d) {
        List32 out,def(d);
        Check(Call(0xac8690,{0,base},{P(&out),PName(k),P(&def)})==P(&out));
        return out.Read();
    }
    void PutBool(const std::string& k,bool v) { Call(0xac8b40,{0,base},{PName(k),v}); }
    void PutInt(const std::string& k,int v) { Call(0xac8b60,{0,base},{PName(k),U(v)}); }
    void PutFloat(const std::string& k,float v) { Call(0xac8b80,{0,base},{PName(k),Bits(v)}); }
    void PutHex(const std::string& k,U v) { Call(0xac8ba0,{0,base},{PName(k),v}); }
    void PutString(const std::string& k,const std::string& v) {
        prefstest::Text s(v);
        Call(0xac8c10,{0,base},{PName(k),P(&s)});
    }
    void PutList(const std::string& k,const Strings& v) {
        List32 list(v);
        Call(0xac8c30,{0,base},{PName(k),P(&list)});
    }
    void Object(const std::string& k,const std::string& value) {
        Check(!script32::Run(data[22],("input="+value).c_str(),"@profile"));
        U ref[5]{};
        blueprint32::Get(base+60,ref,"input");
        Call(0xac8c50,{0,base},{PName(k),P(ref)});
        blueprint32::Release(ref);
    }
    std::string Option(const std::string& k) {
        U ref[5]{};
        Check(Call(0xac8c70,{0,base},{P(ref),PName(k)})==P(ref));
        Check(ref[0]==base+60);
        std::string result;
        if (ref[1]) {
            Check(ref[1]==4);
            result=reinterpret_cast<char*>(Call(0xecd2d0,{0,P(ref)}));
        }
        blueprint32::Release(ref);
        return result;
    }
private:
    reftest::Text name;
    U PName(const std::string& k) { name.assign(k.c_str(),k.size());return P(&name); }
};
} // namespace prefstest
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    bvser32::Redirect();
    return prefstest::Run<prefstest::Original>(argc,argv);
}
