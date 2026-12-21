#include "float_fixture.h"

static void Display(Node& item) {
    floats::Print(U(item.mType)); floats::Print(U(item.mMode));
    floats::Print(U(item.mValue)); floats::Print(U(item.mPrevValue));
    for (bool previous : {false,true}) {
        std::printf("[%s]",ReadText(item,previous).c_str());
        floats::Print(ReadInt(item,previous));
        floats::Print(ReadFloat(item,previous));
    }
}
static void TreeSummary(Node& item) {
    std::printf("(%s ",item.mName.c_str());
    Summary(item);
    for (auto* c=item.FirstChild();c;c=c->NextSibling()) TreeSummary(*c);
    std::putchar(')');
}
static int Exercise(unsigned count) {
    floats::Random random{0x41c770};
    const char* texts[]{"", "0", "123", "-31.75", "  +1e-5", "7.25suffix", "0x7b",
                        "this is a long nonnumeric text value", " +939.14 subunits", "1.2D2", "-0x1"};
    constexpr U edges[]{0,0x80000000,0x7fc00123,0xff800000,0x7f800000,0x4f000000,
                        0xcf000000,0x4effffff,0x7f7fffff,1,0x3fa00000,0xbf400000};
    for (unsigned k=0;k<count;++k) {
        Tree t;
        auto& root=*t.stats.Root();
        auto& sync=FloatNode(t,"Sim_Sync",false);
        auto& dispatch=FloatNode(t,"Sim_Dispatch_Calls",true);
        auto& text=StringNode(t,"Sim_Status");
        auto& number=IntegerNode(t,"Frame_Elapsed");
        auto& sub=FloatNode(t,"Frame_Elapsed_A_veryLongSampleIdentifier",false);
        auto& none=*sync.Parent();
        if (&FloatNode(t,"Sim_Status",true)!=&text ||
            &StringNode(t,"Frame_Elapsed")!=&number) std::abort();
        U index=0;
        for (auto* n : {&root,&sync,&dispatch,&number,&sub,&text,&none}) {
            constexpr U modes[]{0,1,0x7fffffff};
            SetMode(*n,modes[random.Next()%3]);
            n->mPrevValue=int(random.Next());
            SetText(*n,texts[(k+index++)%(sizeof(texts)/sizeof(*texts))]);
        }
        for (unsigned j=0;j<=k%7;++j) {
            const U bits=k%3==0 ? edges[(k/3+j)%12] : floats::Bits(random.Value());
            SetFloat(sync,floats::FromBits(bits),false);
            SetFloat(dispatch,random.Value(),true);
            SetInt(number,int(random.Next()));
            SetFloat(sub,j%2 ? -0.0f : random.Value(),false);
            if (j==0) {
                Display(sync); Display(text); Display(number); Display(none);
                Emit(root);
            }
            if (k%2) Pulse(root,1);
            SampleTree(root,int(random.Next()));
            if (k%4==3) Pulse(none,0x7fffffff);
        }
        Display(sync); Display(text); Display(number);
        TreeSummary(root);
        Report(root,k%4==1 ? 1u : 0u);
        if (k%5==1) ClearHistory(none);
        if (k%5==2) ClearHistory(root);
        ResetTree(none,k%2);
        ResetTree(number,k%3==0);
        if (k%4==2) Pulse(root,0);
        TreeSummary(root);
        Emit(root);
        std::putchar('\n');
    }
    return 0;
}
