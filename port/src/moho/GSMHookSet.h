#pragma once
#include <functional>
#include <memory>
#include <type_traits>
#include <utility>
#include <vector>

namespace Moho {
// Each original registration replaces a single slot. The PC removal routines
// only remove a matching callback. Preserve that rule for the host slots and
// restore any prior hook when an installation ends.
class GSMHookSet {
    struct Token {};
    std::shared_ptr<Token> active=std::make_shared<Token>();
    std::vector<std::function<void()>> cleanup;

    template<class R,class... A> struct Slot {
        std::weak_ptr<Token> token;
        std::function<R(A...)> handler,previous;
        R operator()(A... args) const {
            // A handler may unbind itself during the call.
            auto fn=token.expired()?previous:handler;
            if (fn) return fn(std::forward<A>(args)...);
            if constexpr (!std::is_void_v<R>) return R{};
        }
    };
public:
    GSMHookSet()=default;
    GSMHookSet(const GSMHookSet&)=delete;
    GSMHookSet& operator=(const GSMHookSet&)=delete;
    template<class R,class... A,class F> void Set(std::function<R(A...)>& dst,F fn) {
        using Entry=Slot<R,A...>;
        cleanup.emplace_back([&dst] {
            while (auto* p=dst.template target<Entry>()) {
                if (!p->token.expired()) break;
                auto previous=std::move(p->previous);
                dst=std::move(previous);
            }
        });
        dst=Entry{active,std::move(fn),std::move(dst)};
    }
    ~GSMHookSet() {
        active.reset();
        for (auto i=cleanup.rbegin();i!=cleanup.rend();++i) (*i)();
    }
};
} // namespace Moho
