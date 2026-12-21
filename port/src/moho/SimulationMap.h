#pragma once
#include <memory>

namespace gpg { class BdfIO; }
namespace Moho {
class Sim;
class NavigationManager;

// The simulation and its terrain outlive this owner. Destroy active units
// before releasing the spatial indices and movement layers.
class SimulationMap {
public:
    explicit SimulationMap(Sim&);                                             // 0x83c030
    ~SimulationMap();                                                         // 0x83c1b0
    SimulationMap(const SimulationMap&)=delete;
    SimulationMap& operator=(const SimulationMap&)=delete;
    bool LoadCosts(const char* mapName,gpg::BdfIO* io=nullptr);                // 0x83b9c0
    NavigationManager& Navigation();
private:
    struct State;
    std::unique_ptr<State> mState;
};
} // namespace Moho
