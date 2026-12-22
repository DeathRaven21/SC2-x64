#pragma once
#include "maui_host.h"
#include <cwchar>
#include <vector>

namespace mauitest {
// A private UTF-16 clipboard. The fixture never opens a desktop clipboard.
struct Clipboard {
    std::vector<wchar_t> pending;
    std::wstring data;
    bool open=false,locked=false;
    U Allocate(U flags,U bytes) {
        Check(flags==0x2042 && pending.empty() && bytes%2==0);
        pending.resize(bytes/2);
        return 1;
    }
    U Release(U h) { Check(h==1 && !locked);pending.clear();return 0; }
    wchar_t* Lock(U h) {
        Check(!locked && (h==1 || h==2));
        locked=true;
        return h==1 ? pending.data():data.data();
    }
    U Unlock(U) { Check(locked);locked=false;return 1; }
    U Has(U f) { Check(f==13);return 1; }
    U Begin(U owner) { Check(!owner && !open);open=true;return 1; }
    U End() { Check(!locked && open);open=false;return 1; }
    U Get(U f) { Check(open && f==13);return 2; }
    U Clear() { Check(open);data.clear();return 1; }
    U Publish(U f,U h) {
        Check(open && f==13 && h==1 && !locked && !pending.empty() && !pending.back());
        data=pending.data();
        pending.clear();
        return 1;
    }
    void Trace() {
        Check(!open && !locked && pending.empty());
        for (auto c:data) std::printf("%04x",unsigned(c));
        std::putchar('\n');
    }
};
inline Clipboard clip;
struct Input {
    U type=11,key=0,mods=0;
    float x=0;
};

template<class Host> int InputCases(int argc,char** argv) {
    U n=argc>1?std::atoi(argv[1]):512;
    for (U i=0;i<n;++i) {
        std::printf("Case %u\n",i);
        Host host;
        host.Build();
        host.Run(R"(
            box(edit,10,10,700,20,1)
            function edit:OnTextChanged(new,old) emit('T('..new..'/'..old..')') end
            function edit:OnKeyboardFocusChange() emit("F") end
            function edit:OnCharPressed(code) emit('C'..code) return stop and 0 end
            function edit:OnEnterPressed(t) emit('E'..t) return stop end
            function edit:OnEscPressed(t) emit('Q'..t) return stop end
            function edit:OnNonTextKeyPressed(c,e) emit('N'..c..e.Type..e.KeyCode..e.RawKeyCode) end
        )");
        host.Run(i&1 ? "stop=true":"stop=false");
        auto send=[&](Input ev) {
            host.Event(ev);
            host.Trace();
        };
        if (i&1) host.Probe();
        host.Set("alpha beta gamma");
        host.Enabled((i&4)!=0);
        send({10,8,i%8});
        send({5,301,0,31});
        float a=7.f+float(i%20)*8.f;
        send({5,301,8,a});
        host.Move(a+24,false);
        host.Trace();
        host.Move(a-15,false);
        host.Trace();
        host.Move(i%3?a:a+42,true);
        host.Trace();
        host.Drop();
        send({6,301,8,float(i%17)*8.f+11});
        host.Enabled(true);
        host.Caret(i%15);
        static constexpr U keys[]={8,127,13,27,314,315,316,318,324,3,22,24,32,46,65,233,300,312,317,319,342,398};
        clip.data=L"Ω clip";
        for (U j=0;j<5;++j) {
            U key=keys[(i+j*7)%std::size(keys)];
            send({11,key,(i/22+j)%8});
            clip.Trace();
        }
        host.Clear();
        send({11,27,0});
        host.Set("hello world!");
        send({11,315,0});
        send({11,318,3});
        send({11,3,2});
        clip.Trace();
        send({11,24,2});
        send({11,22,2});
        send({11,233,0});
        send({11,13,0});
        std::printf("%s\n",host.Result().c_str());
        host.End();
    }
    return 0;
}
} // namespace mauitest
