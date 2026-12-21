#pragma once
#include "entity_archive.h"
#include "entity_set.h"
#include "unit_containers.h"
#include "unit_references.h"
#include "unit_ai_links.h"
#include "economy_events.h"
#include "statvalues.h"

namespace unitarchive32 {
using namespace bvser32;

inline void RegisterUnit() {
    entityarchive32::RegisterEntity();
    for (U f:{0x7a1870,0x7a18f0,0x7a3bc0,0x7a1920,0x7a19a0,0x7a19d0,0x7a3c20,0x7a1a00,
              0x7a1b40,0x7a1b70,0x7a3c80,0x7a1ba0}) Call(f);
    stats32::PrepareValues();
    for (U f:{0x5e4070,0x5e4740,0x1079f40,0x1079f60,0x1079f90,0x1079fd0,0x107a010,
              0x10756e0,0x106bf70,0x106bf90,0x106bfb0,0x106bff0,0x106c010,
              0x1078a80,0x1078aa0,0x1078ae0,0x1078b00,0x1078b40,0x1078b60,0x1078ba0,
              0x107c0f0,0x107c110,0x107c150,0x107c170,0x107db10}) Call(f);
    // Both ordinary queues and the immediate list retain their unit owner.
    for (U f:{0x107cb20,0x107cb40,0x107cb80,0x107cc50,0x10709f0,0x107cc70,0x107cc90,
              0x106b1a0,0x106b1c0,0x107cd00,0x107cd20,0x107cd60,0x107cd90,0x107d050,
              0x107d070,0x107d090,0x107d0c0,0x107d100,0x107d3c0,0x107d3e0}) Call(f);
    for (U f:{0x107a700,0x10755c0,0x106d4d0,0x106d590,0x106d900,0x106f590,
              0x106de20,0x106de40,0x106de80,0x106dea0,0x665300,0x665360,0x106dee0,
              0x106f9d0,0x106f9f0,0x106fa30,0x106fd20,0x106fd40,
              0x106ff30,0x106ff50,0x10700b0,0x10701c0,0x10701e0}) Call(f);
    unit32::RegisterRecords();
    unit32::RegisterContainers();
    unit32::RegisterReferences();
    unit32::RegisterAiLinks();
    simecon32::RegisterEconomy();
    unit32::RegisterEconomyEvents();
    for (U f:{0xb6fe20,0xb703a0,0xb5dff0,0x401020,0x401170,0x4022f0,0x106a310,0x106a350,0x106a370,0x106b370,
              0x1068810,0x1067d50,0x1067d70,0x1067db0,0x1067dd0,0x1067cf0,0x1067d10,0x1068a10,
              0x1069960,0x1069980,0x10699c0,0x10699e0,0x1069a20,0x1069a40,0x1069d60,
              0x106f570,0x106b8e0,0x106b900,0x106b880,0x106b8a0,
              0x41bfa0,0x41d380,0x41c270,0x41d3e0,0x41c4e0,0x41d060,0x41e320,
              0x106b9a0,0x106b9c0,0x106ba00,0x106ba20,0x106ba60,0x106ba80,
              0x106bac0,0x106bae0,0x106bb20,0x106bb40,0x106bb80,0x106bba0,
              0x106bbe0,0x106bc00,0x106bc20,0x106bc40,0xb661b0}) Call(f);
}

inline void FinishUnit() {
    for (U f:{0x10adef0,0x10adec0,0x10ade90,0x10ade30}) Call(f);
    scripttask32::Finish();
}

struct World : entityarchive32::World {
    U blueprint[0x900/4]{0x135aef0};
    U unit=Lookup(0x1541984),bp=Lookup(0x1539c60);
    void Bind(U a,bool reading) {
        U refs[][2]{{sim,simType},{P(blueprint),bp}};
        for (auto& ref:refs) {
            if (reading) Call(0xb668c0,{0,0,0,0,0,a},{P(ref)});
            else Call(0xb67050,{P(ref),0,0,0,0,a});
        }
    }
    void Drop(U p) {
        Word(p+0x198)=Allocate(0);
        Call(0x7a6dd0,{},{p});
    }
};
} // namespace unitarchive32
