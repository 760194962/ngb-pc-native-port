#include "d3d/present_stats.h"

#include "common.h"
#include "d3d/frame_clock.h"
#include "d3d/host.h"

#include <algorithm>
#include <cmath>

// From 2.2.35's FlipStats (407583b), reduced to the record and the log; the deadline it learned now lives with the gate
// (frame_clock.cpp), which knows the display's grid.
namespace present_stats {

namespace {

// The Presents not yet seen on the screen, by their id (GetLastPresentCount) modulo the ring
struct Sent {
    int64_t at = 0, tick = 0;
    bool early = false;
};
constexpr uint32_t kRing = 512;
Sent g_sent[kRing];

// Where the statistics stand: restart() clears this
struct Track {
    bool started = false;     // a first statistic since restart()
    UINT last_pc = 0, last_prc = 0;
    int64_t q0 = 0;           // a vblank's time and its refresh count, to measure the refresh from
    UINT r0 = 0;
    double period = 0;        // QueryPerformanceCounter units a refresh; 0 until 60 refreshes were seen
    uint32_t calls = 0;       // after_present calls with no statistic yet
} g;
// The minute's counts, for the log: they go on across a Reset (Alt+Enter)
struct Minute {
    int64_t from = 0;
    uint32_t presents = 0, shown = 0, never = 0, again = 0, disjoint = 0, failed = 0, lag[6] = {};
    uint32_t unfixed = 0; // displays seen while the display kept no fixed refresh (not counted by refresh)
    uint32_t ms[101] = {}; // from the Present to the refresh it was shown at: 0.5 ms bins, the last one 50 ms and more
    double percentile(double p) const
    {
        uint32_t n = 0, seen = 0;
        for (uint32_t c : ms) n += c;
        for (int i = 0; i < 101; i++)
            if ((seen += ms[i]) > (uint32_t)(p * n)) return (i + 0.5) * 0.5;
        return 50;
    }
} m;
bool g_told_none;

int64_t qpc_now()
{
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    return t.QuadPart;
}
int64_t qpc_freq()
{
    static const int64_t f = [] {
        LARGE_INTEGER q;
        QueryPerformanceFrequency(&q);
        return q.QuadPart;
    }();
    return f;
}

void minute_log(int64_t now)
{
    if (!m.from) m.from = now;
    if (now - m.from < 60 * qpc_freq()) return;
    if (m.presents)
        logf("[present] last %.0f s: %u Presents, %u reached the screen, %u never shown, %u refreshes showing one again; Present to "
             "screen median %.1f ms, 97%% %.1f (refreshes 0:%u 1:%u 2:%u 3:%u 4:%u 5+:%u); refresh %.3f ms; %u disjoint, %u failed",
             (double)(now - m.from) / qpc_freq(), m.presents, m.shown, m.never, m.again, m.percentile(0.5), m.percentile(0.97), m.lag[0],
             m.lag[1], m.lag[2], m.lag[3], m.lag[4], m.lag[5], g.period > 0 ? g.period * 1000 / qpc_freq() : 0.0, m.disjoint, m.failed);
    if (m.unfixed)
        logf("[present] %u of them while the display kept no fixed refresh (G-SYNC / FreeSync): not counted by refresh, "
             "the refreshes above mean little then", m.unfixed);
    m = Minute{};
    m.from = now;
}

// A statistic: the last Present the screen took (PresentCount), the refresh it was shown at (PresentRefreshCount), and
// a vblank's refresh count and time (SyncRefreshCount, SyncQPCTime)
void take(const D3DPRESENTSTATS &st)
{
    if (!g.q0) {
        g.q0 = st.SyncQPCTime.QuadPart;
        g.r0 = st.SyncRefreshCount;
    } else if (st.SyncRefreshCount - g.r0 >= 60) {
        g.period = (double)(st.SyncQPCTime.QuadPart - g.q0) / (st.SyncRefreshCount - g.r0);
        if (st.SyncRefreshCount - g.r0 >= 6000) { // a fresh base now and then: a mode change moves the refresh
            g.q0 = st.SyncQPCTime.QuadPart;
            g.r0 = st.SyncRefreshCount;
        }
    }
    if (!g.started) {
        g.started = true;
        g.last_pc = st.PresentCount;
        g.last_prc = st.PresentRefreshCount;
        return;
    }
    if (st.PresentCount == g.last_pc) return;
    const UINT ids = st.PresentCount - g.last_pc, refs = st.PresentRefreshCount - g.last_prc;
    m.shown++;
    // A display without a fixed refresh (G-SYNC / FreeSync) does not count its refreshes as it shows frames: counted so,
    // 1400-2200 Presents a minute came out "never shown" on the RTX 3060 at 60 Hz with G-SYNC while a capture saw none lost
    const bool by_refresh = frame_clock::display_keeps_fixed_refresh();
    if (!by_refresh) m.unfixed++;
    if (by_refresh && ids > refs) m.never += ids - refs;
    if (by_refresh && refs > ids) m.again += refs - ids;
    // the Presents between the last one shown and this one were never shown
    for (UINT k = g.last_pc + 1; k != st.PresentCount; k++) {
        const Sent &s = g_sent[k % kRing];
        if (s.tick) frame_clock::frame_shown(s.at - s.tick, 0, s.early);
    }
    const Sent &s = g_sent[st.PresentCount % kRing];
    if (g.period > 0 && s.at) {
        const double shown = (double)st.SyncQPCTime.QuadPart + ((double)st.PresentRefreshCount - st.SyncRefreshCount) * g.period;
        m.lag[std::clamp((int)std::floor((shown - s.at) / g.period + 0.5), 0, 5)]++;
        m.ms[std::clamp((int)((shown - s.at) * 2000 / qpc_freq()), 0, 100)]++;
        if (s.tick) frame_clock::frame_shown(s.at - s.tick, std::max<int64_t>(1, (int64_t)shown - s.tick), s.early);
    }
    g.last_pc = st.PresentCount;
    g.last_prc = st.PresentRefreshCount;
}

} // namespace

void after_present(int64_t sent, int64_t tick, bool early)
{
    const host3d::PresentationState p = host3d::presentation();
    if (p != host3d::PresentationState::ExclusiveFlip && p != host3d::PresentationState::WindowedFlip) return;
    IDirect3DDevice9 *dev = host3d::dev();
    IDirect3DSwapChain9 *s = nullptr;
    IDirect3DSwapChain9Ex *sc = nullptr;
    if (!dev || FAILED(dev->GetSwapChain(0, &s)) || !s) return;
    s->QueryInterface(__uuidof(IDirect3DSwapChain9Ex), (void **)&sc);
    s->Release();
    if (!sc) return;
    UINT id = 0;
    if (SUCCEEDED(sc->GetLastPresentCount(&id))) g_sent[id % kRing] = {sent, tick, early};
    D3DPRESENTSTATS st = {};
    const HRESULT hr = sc->GetPresentStats(&st);
    sc->Release();
    m.presents++;
    if (hr == D3DERR_PRESENT_STATISTICS_DISJOINT) { // the screen's mode changed, or another program took it: start over
        m.disjoint++;
        g.started = false;
        g.q0 = 0;
        g.period = 0;
    } else if (FAILED(hr) || !st.PresentCount || !st.SyncQPCTime.QuadPart) {
        m.failed += FAILED(hr);
        if (!g.started && ++g.calls == 600 && !g_told_none) {
            g_told_none = true;
            logf("[present] no present statistics here (last 0x%08lx): what reached the screen is not known, low-latency present keeps "
                 "its fixed margin", (unsigned long)hr);
        }
    } else {
        take(st);
    }
    minute_log(qpc_now());
}

bool live() { return g.started; }

void restart()
{
    g = Track{};
    for (Sent &s : g_sent) s = Sent{};
    frame_clock::early_restart();
}

} // namespace present_stats
