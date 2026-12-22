#pragma once
#include "AsyncThreadedNetworkCall.h"
#include "asyncnetwork_fixture.h"

namespace asyncnetwork {
struct Queue : Schedule {
    using Call=Moho::AsyncThreadedNetworkCall;
    struct Thread final : Call::Worker {
        Queue& owner;
        explicit Thread(Queue& queue):owner(queue) {}
        ~Thread() override { std::printf(" release"); }
        void Join() override { std::printf(" join");if (owner.pending) owner.Pump(); }
    };
    std::function<void()> invoke;
    void Pump() { Run(invoke); }
    Call::Services Services() {
        Call::Services services;
        services.launch=[this](std::function<void()> worker) {
            Launched();
            invoke=std::move(worker);
            return std::make_unique<Thread>(*this);
        };
        services.name=[](const char* text) { std::printf(" name%s",text); };
        services.sleep=[this](U milliseconds) {
            Sleep(milliseconds);
            if (waitPump && !inside && pending) Pump();
        };
        return services;
    }
};
} // namespace asyncnetwork
