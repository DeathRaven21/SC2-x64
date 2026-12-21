#include "AiBrainLuaInternal.h"
#include "AiBrainSkirmishState.h"
#include "Disk.h"
#include "LuaTable.h"
#include "LuaUtility.h"
#include "gpg/Log.h"
#include <cstdio>
#include <ostream>

namespace Moho {
namespace {
constexpr auto dataPath="/lua/ai/skirmish/NeuralNetData.lua";

LuaObject ImportNetworks(Sim* sim) {
    if (!sim || !sim->mLua) throw LuaRuntimeError("neural data needs a simulation script state");
    auto* state=sim->mLua;
    auto table=LuaImport(state,dataPath);
    if (!table.Push()) return {};
    LuaObject result(state,-1);
    lua_pop(state,1);
    return result;
}

struct Shape {
    int inputs,hidden,outputs;
    static int Count(const LuaObject& table,const char* key) {                 // 0xecc260
        auto field=LuaRawField(table,key);
        auto value=field.PushArgument();
        if (!value.State()) return 0;
        int count=value.ToInteger();
        lua_pop(value.State(),1);
        return count;
    }
    explicit Shape(const LuaObject& table)
        : inputs(Count(table,"NumInputNodes")),hidden(Count(table,"NumHiddenNodes")),
          outputs(Count(table,"NumOutputNodes")) {}
};

std::string Key(const LuaObject& key) {                                       // 0xecd2d0
    auto value=key.PushArgument();
    if (!value.State()) throw LuaRuntimeError("missing neural network name");
    auto* text=value.ToString();
    std::string name=text ? text:"";
    lua_pop(value.State(),1);
    if (!text) throw LuaRuntimeError("invalid neural network name");
    return name;
}

void ReadWeights(LuaTableIterator& it,std::vector<float>& weights) {
    for (auto& w:weights) {
        if (!it) throw LuaRuntimeError("missing neural network weight");
        auto value=it.Value().PushArgument();
        if (!value.State()) throw LuaRuntimeError("invalid neural network weight");
        w=value.ToNumber();                                                    // 0xecd260
        lua_pop(value.State(),1);
        ++it;
    }
}

void ReadLayer(NeuralNetworkLayer& layer,const LuaObject& data,const char* weights,const char* biases) {
    LuaTableIterator matrix(LuaRawField(data,weights));
    for (auto& row:layer.mWeights) ReadWeights(matrix,row);
    LuaTableIterator bias(LuaRawField(data,biases));
    ReadWeights(bias,layer.mBiasWeights);
}

void WriteWeights(std::ostream& file,const std::vector<float>& weights) {
    for (float w:weights) {
        char buffer[96];
        std::snprintf(buffer,sizeof buffer,"        %f,\n",double(w));
        file<<buffer;
    }
}

void WriteLayer(std::ostream& file,const NeuralNetworkLayer& layer,const char* name) {
    file<<"    "<<name<<"Weights = {\n";
    for (auto& row:layer.mWeights) WriteWeights(file,row);
    file<<"    },\n\n    "<<name<<"BiasWeights = {\n";
    WriteWeights(file,layer.mBiasWeights);
    file<<"    },\n";
}
} // namespace

void NeuralNetwork::LoadWeights() {
    auto all=ImportNetworks(mSim);
    if (!LuaIsTable(all)) return;
    auto data=LuaRawField(all,mName.c_str());
    if (!LuaIsTable(data)) return;
    Shape shape(data);
    if (shape.inputs!=mInput.mNodes || shape.hidden!=mHidden.mNodes || shape.outputs!=mHidden.mChildNodes)
        return;
    ReadLayer(mInput,data,"InputWeights","InputBiasWeights");
    ReadLayer(mHidden,data,"HiddenWeights","HiddenBiasWeights");
}

void NeuralNetwork::Dump(std::ostream& file) const {
    file<<mName<<" = {\n    NumInputNodes = "<<mInput.mNodes
        <<",\n    NumHiddenNodes = "<<mHidden.mNodes
        <<",\n    NumOutputNodes = "<<mHidden.mChildNodes<<",\n";
    WriteLayer(file,mInput,"Input");
    file<<'\n';
    WriteLayer(file,mHidden,"Hidden");
    file<<"}\n\n";
}

void CAiBrain::LoadNetData() {
    auto all=ImportNetworks(mSim);
    if (!LuaIsTable(all)) return;
    for (LuaTableIterator it(all);it;++it) {
        auto& data=it.Value();
        if (!LuaIsTable(data) || LuaIsNil(LuaRawField(data,"NumInputNodes"))) continue;
        auto name=Key(it.Key());
        Shape shape(data);
        // The second import is intentional. The original calls the same
        // per-network loader used when a platoon acquires a network.
        AddNeuralNetwork(name,shape.inputs,shape.hidden,shape.outputs).LoadWeights();
        gpg::LOG_Printf("*AI DEBUG: Adding Neural Network - %s",name.c_str());
    }
}

void CAiBrain::DumpNetData(AiBrainLuaHost& host) const {
    auto* fs=DISK_GetFileSystem();
    if (!fs) return;
    auto path=fs->Resolve(dataPath);
    auto& nets=mSkirmish->mNetworks;
    if (path.empty() || nets.empty()) return;
    if (auto file=host.OpenNeuralOutput(path))
        for (auto& [name,net]:nets) net->Dump(*file);
}

namespace ai_lua {
namespace {
int DumpNetData(lua_State*,CAiBrain& brain,AiBrainLuaHost& host) {              // 0x649af0
    brain.DumpNetData(host);
    return 0;
}
int LoadNetData(lua_State*,CAiBrain& brain,AiBrainLuaHost&) {                   // 0x649c20
    brain.LoadNetData();
    return 0;
}
} // namespace
const LuaBinding neuralMethods[]{
    {"DumpNetData","Dumps neural net data",Method<DumpNetData>},
    {"LoadNetData","Loads default neural network data",Method<LoadNetData>}
};
} // namespace ai_lua
} // namespace Moho
