// Per-tick snapshots. A false or absent table must leave pending events
// for the next tick. Replacing the global during the first event takes
// effect on the next batch. A failing callback must not suppress siblings.
namespace scrdisk {
static int Run(int count,const char* file) {
    FILE* stream=std::fopen(file,"w+b");
    if (!stream) return 2;
    Session session;
    session.Run(R"lua(
        function a(p,n) result=result..'['..p..':'..string.format('%.0f',n)..']' end
        function b(p,n) result=result..'+'..#p end
        function bad(p,n) result=result..'!'; error('fixture') end
        function replace(p,n) result=result..'='; __diskwatch={b} end
    )lua");
    const char* tables[]={"{}","{a}","{a,b}","{bad,a,b}","{replace,a}","{b,a,b}","{b,bad,bad,a}"};
    for (unsigned i=0;i<unsigned(count);++i) {
        session.Begin();
        session.Run(i&1?"result='' __diskwatch=false":"result='' __diskwatch=nil");
        session.Tick();
        session.Send("first.lua",i%6);
        session.Tick();
        session.Run(std::string("__diskwatch=")+tables[i%7]);
        for (unsigned j=0;j<i%4;++j)
            session.Send("maps/scripts/short/another_shared_script_"+std::to_string(i+j)+".lua",
                j==0?~i:j==1?0x80000000u+i:0x1000001u+i);
        session.Tick();
        session.Send("last.lua",0);
        session.Tick();
        session.Tick();
        session.Send("unsaved.lua",3);
        std::rewind(stream);
        session.Save(stream,i%2);
        const auto n=std::ftell(stream);
        Check(n>0 && n<128);
        std::rewind(stream);
        for (int j=0;j<n;++j) std::printf("%02x",std::fgetc(stream));
        session.End();
        std::rewind(stream);
        session.Load(stream);
        Check(std::ftell(stream)==n);
        session.Tick();
        session.Send("restored.lua",i);
        session.Tick();
        session.End();
        std::printf(" %s\n",session.Result().c_str());
    }
    std::fclose(stream);
    std::remove(file);
    return 0;
}
} // namespace scrdisk
