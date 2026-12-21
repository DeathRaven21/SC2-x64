namespace shaderops {
static int Run(U n) {
    Prepare();
    Start();
    floats::Random random{0xb1fb293a};
    for (U i=0;i<n;++i) {
        created=released=0;
        maxAniso=i%17;
        result=(i&1) ? E_FAIL : S_OK;
        missingStage=(i%9==1);
        render[0]={27,i&1,2};
        render[1]={15,(i>>1)&1,0};
        render[2]={27,~i,3};
        render[3]={14,random.Next(),1};
        sampler[0]={10,3,0};
        sampler[1]={5,random.Next(),(i&2)?3u:1u};
        sampler[2]={6,4,(i&4)?3u:2u};
        sampler[3]={10,2,0};
        sampler[4]={5,4,3};
        sampler[5]={10,8,0};
        extra[0]={7,random.Next(),0};
        extra[1]={8,random.Next(),0};
        Begin();
        Bind(-1,"diffuse","linear");
        Set(-1);
        Global("QUALITY","LOW",{"primary","fx"});
        Global("quality","low",{"unused","names"});
        Global("COLOR_SCALE_DEFINE","1",{"other","Primary"});
        Global("empty","none",{});
        Defines a{{"LIT","True"},{"SHADOW","Opaque"}};
        Defines b{{"shadow","OPAQUE"},{"lit","true"}};
        Defines c{{"LIT","true"},{"lit","TRUE"}};
        Defines d{{"alpha_test","0"}};
        std::string file="/effects/primary.hlsl";
        auto first=FindProgram(file,"Primary",a,"Blend",11,true,true);
        FindProgram("/EFFECTS/PRIMARY.HLSL","PRIMARY",b,"BLEND",32,false,true);
        FindProgram(file,"Primary",c,"Blend",1,false,true);
        auto second=FindProgram(file,"Primary",b,"missing",2,true,true);
        auto third=FindProgram(file,"Primary",a,"Blend",2,true,false);
        auto alpha=FindProgram(file,"Other",d,"Blend",2,true,true);
        FindProgram(file,"Other",d,"no-state",2,true,true);
        FindProgram("error.hlsl","Fail",{},"missing",2,false,false);
        Bind(first,"Diffuse","Linear");
        Bind(first,"diffuse","bogus");
        Bind(first,"unused","LINEAR");
        Bind(first,"another-missing-texture","Linear");
        Bind(second,"DIFFUSE","Linear");
        Query(first,a,"blend");
        Query(alpha,d,"bad");
        Query(second,b,"missing");
        Query(-1,d,"blend");
        Override(true);
        Set(first);
        Set(second);
        Set(third);
        Set(99);
        Apply();
        Override(false);
        Filter(0);
        Filter(1+random.Next()%32);
        Mip(i%16,i%8,i%3 ? random.Value() : floats::FromBits(random.Next()));
        Global("QUALITY","high",{"primary"});
        Recompile();
        Bind(first,"Diffuse","Linear");
        Bind(first,"unused","Linear");
        Set(first);
        Global("quality","high",{"fx","missing","other"});
        Recompile();
        Set(alpha);
        for (U j=0;j<i%13;++j)
            FindProgram(file,"fx",{{"id",std::to_string(j)}},"blend",random.Next(),j&1,i&1);
        Bind(first,"diffuse","linear");
        End();
        Expect(released==created);
        std::putchar('\n');
    }
    return 0;
}
} // namespace shaderops
