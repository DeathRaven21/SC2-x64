#pragma once
#include "propcreate_fixture.h"

namespace propcreate {
constexpr U first=0x2ff00000u;
template<class Client> void Orders(Client& client,const Scene& scene) {
    client.Allow(false);
    client.Create(scene.props[0]);
    client.Check(0);
    client.Allow(true);
    for (U i=0;i<Scene::slots;++i) {
        client.Create(scene.props[i]);
        client.Check(i==0 ? 1:i);
    }
    client.Allow(false);
    client.Warp(first,scene.props[1]);
    client.Destroy(first+1);
    client.Check(3);
    client.Allow(true);
    client.Warp(first,scene.props[1]);
    client.Check(3);
    client.Destroy(first+1);
    client.Check(2);
    client.Check(2);
}
} // namespace propcreate
