#include "NeuralNetworkLinks.h"
#include "NeuralNetwork.h"
#include "gpg/RVectorType.h"

namespace gpg {
// Old brains use this typed map with unowned network pointers. Its keys
// are plain archive strings. The current format takes ownership explicitly.
template<> void RMapType<std::string,Moho::NeuralNetwork*>::Load(            // 0x633f20
    ReadArchive* a,void* p,int,RRef* owner) {
    auto& map=*static_cast<Map*>(p);
    unsigned count=0;
    a->ReadUInt(&count);
    map.clear();
    for (unsigned i=0;i<count;++i) {
        std::string key;
        Moho::NeuralNetwork* network=nullptr;
        a->ReadString(&key);
        a->Read(RTYPE_Of<Moho::NeuralNetwork*>(),&network,owner);
        map.emplace(std::move(key),network);
    }
}
template<> void RMapType<std::string,Moho::NeuralNetwork*>::Save(            // 0x6340a0
    WriteArchive* a,void* p,int,RRef* owner) {
    const auto& map=*static_cast<const Map*>(p);
    a->WriteUInt(unsigned(map.size()));
    for (auto& entry:map) {
        a->WriteString(entry.first);
        a->WritePointer(REF_MakeDynamic(entry.second),kTrackUnowned,owner);
    }
}
} // namespace gpg

namespace Moho {
void NEURAL_RegisterLinks() {
    NEURAL_RegisterArchive();
    gpg::RPointerType<NeuralNetwork>::Get();                                  // 0x634880
    gpg::RTYPE_RegisterVector<NeuralNetwork*>(                                // 0x66b260
        ".?AV?$vector@PAVNeuralNetwork@Moho@@V?$allocator@PAVNeuralNetwork@Moho@@@std@@@std@@");
    static gpg::RMapType<std::string,NeuralNetwork*> names(                    // 0x639290
        ".?AV?$map@V?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@PAVNeuralNetwork@Moho@@"
        "U?$less@V?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@@2@"
        "V?$allocator@U?$pair@$$CBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@"
        "PAVNeuralNetwork@Moho@@@std@@@2@@std@@");
}
} // namespace Moho