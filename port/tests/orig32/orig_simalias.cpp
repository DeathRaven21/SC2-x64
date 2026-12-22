#include "console.h"
#include "script_state.h"
#include "../simalias_fixture.h"

namespace ui {
using namespace console32;
static U& W(U a) { return *reinterpret_cast<U*>(a); }

struct Alias { U start,obj,finish; };
static constexpr Alias aliases[]={
    {0x106c590,0x18d5398,0x10a4a50},
    {0x106c610,0x18d53d4,0x10a4ac0},
    {0x106c690,0x18d5410,0x10a4b30},
    {0x106c710,0x18d544c,0x10a4ba0},
    {0x106c790,0x18d5488,0x10a4c10},
    {0x106c810,0x18d54c4,0x10a4c80},
    {0x106c890,0x18d5500,0x10a4cf0},
    {0x106c910,0x18d553c,0x10a4d60},
    {0x106c990,0x18d5578,0x10a4dd0},
    {0x106dd20,0x18d6954,0x10a5a60},
    {0x106dda0,0x18d6990,0x10a5ad0},
    {0x106f450,0x18d7bec,0x10a6ac0},
    {0x1070ce0,0x18d8b58,0x10a83a0},
    {0x1070d60,0x18d8b94,0x10a8410},
    {0x1074ab0,0x18da6f8,0x10a9ea0},
    {0x1074b30,0x18da734,0x10a9f10},
    {0x1075a10,0x18db334,0x10aa8c0},
    {0x10765d0,0x18dbb74,0x10aaf30},
    {0x1076640,0x18dbbac,0x10aafa0},
    {0x10766b0,0x18dbbe4,0x10ab010},
    {0x1076720,0x18dbc1c,0x10ab080},
    {0x1076790,0x18dbc54,0x10ab0f0},
    {0x1076800,0x18dbc8c,0x10ab160},
    {0x1076870,0x18dbcc4,0x10ab1d0},
    {0x10768e0,0x18dbcfc,0x10ab240},
    {0x1076950,0x18dbd34,0x10ab2b0},
    {0x10769c0,0x18dbd6c,0x10ab320},
    {0x1076a30,0x18dbda4,0x10ab390},
    {0x1076aa0,0x18dbddc,0x10ab400},
    {0x1076b10,0x18dbe14,0x10ab470},
    {0x1076b80,0x18dbe4c,0x10ab4e0},
    {0x1076bf0,0x18dbe84,0x10ab550},
    {0x1076c90,0x18dbf68,0x10ab5f0},
    {0x1076d10,0x18dbfa4,0x10ab660},
    {0x1076d90,0x18dbfe0,0x10ab6d0},
    {0x1076e10,0x18dc01c,0x10ab740},
    {0x1076e90,0x18dc058,0x10ab7b0},
    {0x1076f10,0x18dc094,0x10ab820},
    {0x1077090,0x18dc3e8,0x10ab9a0},
    {0x1077240,0x18dc5fc,0x10abb30},
    {0x10774f0,0x18dc7bc,0x10abfe0},
    {0x1077560,0x18dc7f4,0x10ac050},
    {0x10777b0,0x18dc8e4,0x10ac2e0},
    {0x1078020,0x18dcff4,0x10ac890},
    {0x1078320,0x18dd23c,0x10acd70},
    {0x1078c20,0x18de2d4,0x10ad210},
    {0x1078ca0,0x18de310,0x10ad280},
    {0x1078d20,0x18de34c,0x10ad2f0},
    {0x1078da0,0x18de388,0x10ad360},
    {0x1079160,0x18de668,0x10ad710},
    {0x10791e0,0x18de6c4,0x10ad780},
    {0x1079260,0x18de720,0x10ad7f0},
    {0x1079cc0,0x18deea8,0x10adb90},
    {0x1079d40,0x18deee4,0x10adc00},
    {0x1079dc0,0x18def20,0x10adc70},
    {0x107a120,0x18df178,0x10ae3d0},
    {0x107a190,0x18df1b0,0x10ae440},
    {0x107a440,0x18df248,0x10ae4b0},
    {0x107aa10,0x18df6c4,0x10ae780},
    {0x107aa90,0x18df700,0x10ae7f0},
    {0x107bd60,0x18e14a0,0x10ae8a0},
    {0x107bdd0,0x18e14d8,0x10ae910},
    {0x107be40,0x18e1510,0x10ae980},
    {0x107beb0,0x18e1548,0x10ae9f0},
    {0x107bf20,0x18e1580,0x10aea60},
    {0x107bf90,0x18e15b8,0x10aead0},
    {0x107c420,0x18e1900,0x10aeca0},
    {0x107d910,0x18e2df4,0x10af980},
    {0x107dcf0,0x18e3368,0x10afe00},
    {0x107de20,0x18e3550,0x10afe70},
    {0x107e1e0,0x18e3820,0x10b0620},
    {0x107e260,0x18e385c,0x10b0690},
    {0x107e2e0,0x18e3898,0x10b0700},
    {0x107e360,0x18e38d4,0x10b0770},
    {0x107e7a0,0x18e3be4,0x10b0dd0},
    {0x107eb20,0x18e3d10,0x10b0ef0},
    {0x107f140,0x18e471c,0x10b1140},
    {0x107f2c0,0x18e4800,0x10b13b0},
    {0x107f340,0x18e483c,0x10b1420},
    {0x107f3c0,0x18e4878,0x10b1490},
    {0x107f440,0x18e48b4,0x10b1500},
    {0x107f4c0,0x18e48f0,0x10b1570},
    {0x107f530,0x18e4944,0x10b1610},
    {0x107f5a0,0x18e497c,0x10b1680},
    {0x107f610,0x18e49b4,0x10b16f0},
    {0x107f680,0x18e49ec,0x10b1760},
    {0x107f6f0,0x18e4a24,0x10b17d0},
    {0x107f760,0x18e4a5c,0x10b1840},
    {0x107fbd0,0x18e4ce8,0x10b1b10},
    {0x107fc50,0x18e4d24,0x10b1b80},
    {0x107fcd0,0x18e4d60,0x10b1bf0},
    {0x107fd50,0x18e4d9c,0x10b1c60},
    {0x107fed0,0x18e4eb0,0x10b1dd0},
    {0x10800e0,0x18e5108,0x10b2250},
    {0x10803a0,0x18e5674,0x10b22c0},
    {0x1080410,0x18e56ac,0x10b2330},
    {0x1080480,0x18e56e4,0x10b23a0},
    {0x10805e0,0x18e5938,0x10b2410},
    {0x1080650,0x18e5970,0x10b2480},
    {0x1081b50,0x18e6b08,0x10b3c60},
    {0x1082af0,0x18e7b68,0x10b52b0},
    {0x1082b70,0x18e7ba4,0x10b5320},
    {0x1082bf0,0x18e7be0,0x10b5390},
    {0x1082c70,0x18e7c1c,0x10b5400},
    {0x1082d60,0x18e7cd4,0x10b5520},
    {0x1082de0,0x18e7d10,0x10b5590},
    {0x1082e60,0x18e7d4c,0x10b5600},
    {0x1082ee0,0x18e7d88,0x10b5670},
    {0x1082f60,0x18e7dc4,0x10b56e0},
    {0x1083050,0x18e7e7c,0x10b5800},
    {0x10830d0,0x18e7eb8,0x10b5870},
    {0x1083150,0x18e7ef4,0x10b58e0},
    {0x10831d0,0x18e7f30,0x10b5950},
    {0x1085200,0x18e9bd8,0x10b8730},
    {0x1085280,0x18e9c14,0x10b87a0},
    {0x1085300,0x18e9c50,0x10b8810},
    {0x1085380,0x18e9c8c,0x10b8880},
    {0x1085400,0x18e9cc8,0x10b88f0},
    {0x1085770,0x18e9f88,0x10b8f80},
    {0x10857f0,0x18e9fc4,0x10b8ff0},
    {0x108ab90,0x18ed584,0x10bc5b0},
    {0x108ac00,0x18ed5bc,0x10bc620},
    {0x108ac70,0x18ed5f4,0x10bc690},
};
struct Manager {
    U* vt;
    U slots[18]{};
    Manager() : vt(slots) { slots[17]=P(reinterpret_cast<void*>(&Send)); }
    static void __thiscall Send(Manager*,U* msg) {
        simcmd::Packet(reinterpret_cast<const char*>(msg[0]),msg[1]-msg[0]);
    }
};
struct Original {
    struct Node {
        Node *left,*parent,*right;
        U key,ptr,next;
        unsigned char color,nil;
    };
    static_assert(sizeof(Node)==28);
    U entities[16][0x1ac/4]{};
    U view[0x520/4]{},driver[0x70/4]{},marshaller[2]{};
    Manager manager;
    script32::State state;
    static int __stdcall Counter(int64_t* p) { *p=ticks;return 1; }
    static int __stdcall Signal(U id) { Check(id==901);++signals;return 1; }
    Original() {
        Check(!state.Run(translate));
        W(0x18ca654)=P(state.wrapper);
        W(0x18ca63c)=P(view);
        SetImport(0x10c5464,reinterpret_cast<void*>(&Counter));
        SetImport(0x10c55b4,reinterpret_cast<void*>(&Signal));
        Call(0x7f0970,{P(marshaller),P(&manager)});
        driver[0]=0x13808a4;
        driver[0x28/4]=P(marshaller);
        driver[0x48/4]=901;
        for (const auto& a:aliases) Call(a.start);
        Call(0x108d3d0);
    }
    ~Original() {
        W(0x18ca654)=W(0x18ca63c)=W(0x18f0698)=0;
        Call(0x10be0f0);
        for (U n=sizeof aliases/sizeof *aliases;n>0;--n) Call(aliases[n-1].finish);
        for (auto* name:names) Check(!FindCommand(name));
    }
    void Describe(const char* name) {
        auto* c=FindCommand(name);
        Check(c!=nullptr);
        Output(c->name);Output(c->help);
    }
    void Run(const Test& t) {
        Node head{},nodes[16]{};
        head.nil=head.color=1;
        head.parent=head.left=head.right=&head;
        U n=0;
        auto append=[&](Node* node,U ptr) {
            node->left=node->right=&head;
            node->parent=head.right;
            node->ptr=ptr;
            node->key=n++;
            if (head.right==&head) head.parent=head.left=node;
            else head.right->right=node;
            head.right=node;
        };
        for (U id:t.input.ids) {
            entities[n][0x1a8/4]=id;
            append(nodes+n,P(entities[n])+8);
        }
        if (t.expired) {
            auto* expired=reinterpret_cast<Node*>(Call(0xefe00e,{},{sizeof(Node)}));
            *expired=Node{};
            append(expired,0);
        }
        view[0x4d0/4]=P(&head);view[0x4d4/4]=n;
        view[0x4c0/4]=t.input.army;
        std::memcpy(view+0x510/4,t.input.point,12);
        W(0x18f0698)=t.session?P(driver):0;
        driver[0x24/4]=t.beat;
        std::memcpy(driver+0x40/4,&t.epoch,8);
        std::memcpy(driver+0x60/4,&t.pending,8);
        ExecuteCommand(t.command.c_str());
        Check(driver[0x30/4]==0);
        Number(view[0x4d4/4]);
        Number(driver[0x60/4]);Number(driver[0x64/4]);
        if (t.session && t.beat%31==2) {
            U result=0,ids[10]{},point[3]{};
            Call(0x402ec0,{0,P(ids+2)});
            Check(Call(0x86bb50,{0,P(driver)},{P(&result),P("capture"),P(point),~0u,P(ids)})==P(&result));
            Number(result);
        }
    }
};
} // namespace ui
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    // Keep the original interning code for the live Lua state used by LOC.
    console32::PrepareOutput();
    Call(0x417a30);
    Call(0x420030);
    int result;
    {
        console32::Handler handler(0,[](uint32_t,const char* s){ui::Output(s);});
        handler.Add();
        result=ui::Cases<ui::Original>(argc>1?std::atoi(argv[1]):512);
    }
    console32::FinishCommands();
    return result;
}
