#include "gsmtrees_native.h"
#include "gsmconnections_fixture.h"

namespace gsmtrees {
struct NativeConnections {
    Moho::GSMConnection link;
    Moho::GSMConnectionAdapter& adapter=link.Adapter();
    void Receive(U,const std::vector<unsigned char>& data) {
        Moho::CMessage message(0x89,U(data.size()));
        std::memcpy(message.Payload(),data.data(),data.size());
        Check(adapter.Receive(message,nullptr));
    }
    void Show(Trial t) {
        Moho::GSMConnection::Lobby snapshot;
        auto& rows=snapshot.connections;
        for (U n:t.Order(11)) {
            U id=t.Key(n);
            Check(rows.emplace(id,adapter.Connections(id)).second);
            Check(!rows.emplace(id,adapter.Connections(id)).second);
        }
        ShowRows(rows);
        if (!rows.empty()) {
            rows.rbegin()->second=rows.begin()->second;
            auto& other=rows.rbegin()->second;
            rows.rbegin()->second=other;
            ShowRows(rows);
            auto a=std::next(rows.begin(),rows.size()/4);
            auto b=std::prev(rows.end(),rows.size()/4);
            Check(rows.erase(a,b)==b);
        }
        ShowRows(rows);
    }
    void Test(Trial t) { Connections(*this,t); }
};
} // namespace gsmtrees
int main(int argc,char** argv) { return gsmtrees::Run<gsmtrees::NativeConnections>(argc,argv); }
