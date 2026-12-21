// Synchronization primitives are the only scripted operations. Each side
// runs its own lock, unlock, timeout and waiter bookkeeping.
static void NestedTimeout() {
    s.nested = true;
    Check(!Timed(s.now));
    s.nested = false;
}
static U Create() {
    const U id = ++s.created;
    std::printf(" +%u", id);
    if (s.raceCreation) {
        // A second caller installs an event before the first returns.
        s.raceCreation = false;
        NestedTimeout();
    }
    return id;
}
static void Close(U id) {
    ++s.closed;
    std::printf(" -%u", id);
}
static void Signal(U id) {
    Check(!s.pending);
    s.pending = true;
    ++s.signaled;
    std::printf(" !%u", id);
}
static bool Wait(U id, U ms) {
    ++s.waits;
    std::printf(" %u:%08x", id, ms);
    if (s.pending) {
        s.pending = false;
        return true;
    }
    if (s.nested) return false;
    SetTime(s.now + 375);
    if (s.nestedWait) NestedTimeout();
    if (!s.races && s.timeout) return false;
    Release();
    Check(s.pending);
    if (s.races) {
        // Another caller takes the released lock before this waiter runs.
        --s.races;
        Acquire();
    } else if (s.releaseTwice) {
        // A signal is already pending. The next unlock must coalesce.
        Acquire();
        Release();
    }
    s.pending = false;
    return true;
}
static int Run(unsigned count) {
    Prepare();
    // The x86 Stats::Remove path attempts recursive ownership. When a
    // simulated wait fails, both guards release. The second release sets
    // the lock and signal bits together. Consume that signal, time out
    // on the stale lock bit, then clear it before tearing down the mutex.
    s = {};
    s.failed = s.timeout = true;
    SetTime(Epoch);
    {
        Mutex mutex;
        active = &mutex;
        Acquire();
        { Guard second(true); }
        Release();
        Check(s.pending);
        Check(!Timed(s.now) && !s.pending);
        Release();
    }
    Check(s.closed == 1 && s.signaled == 1 && s.waits == 3);
    std::putchar('\n');
    floats::Random random{0xc05a55e5u};
    for (unsigned i = 0; i < count; ++i) {
        s = {};
        s.raceCreation = (i & 1) != 0;
        s.nestedWait = (i & 2) != 0;
        s.releaseTwice = (i & 4) != 0;
        s.timeout = (i & 8) != 0;
        s.failed = (i & 16) != 0;
        s.races = random.Next() % 5;
        SetTime(Epoch + random.Next() * 100000LL);
        ResetClock();
        const Tick deadlines[]{s.now - 1, s.now, s.now + 1, s.now + 999,
                               s.now + 1000, s.now + 100000, s.now + 4294967296000LL, Infinity};
        const Tick deadline = deadlines[i / 32 % 8];
        {
            Mutex mutex;
            active = &mutex;
            { Guard skip(false); }
            { Guard immediate(true); }
            { Guard deferred(false); deferred.Lock(); }
            Check(!s.created && !Reads());
            // Even an expired deadline may acquire a free mutex.
            Check(Timed(s.now - 1) && !Reads());
            bool granted = Timed(deadline);
            Check(granted != s.timeout);
            Release();
            std::printf(" =%u", U(granted));

            // Reuse the installed event and exercise the infinite wait path.
            s.timeout = false;
            Acquire();
            { Guard guard(false); guard.Lock(); }
            Check(Timed(s.now));
            Release();
        }
        Check(s.created == s.closed && !s.pending);
        std::printf(" (%u,%u,%u,%u)\n", s.created, s.signaled, s.waits, Reads());
    }
    return 0;
}
