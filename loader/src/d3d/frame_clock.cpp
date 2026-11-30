#include "d3d/frame_clock.h"

#include "common.h"
#include "d3d/frame_clock_model.h"
#include "d3d/host.h"
#include "d3d/present_stats.h"

#include <algorithm>
#include <atomic>
#include <string>
#include <vector>
#include <dwmapi.h>
#include <mmsystem.h>

namespace frame_clock {

namespace {

std::atomic<double> g_tick_period{kConsolePeriod};

// How long after its tick each Present came (before any hold): 0.25 ms bins to 20 ms, the last one beyond. Two copies:
// one for the minute log, one for the hold's estimate every 2 s.
struct PresentTimes {
    static constexpr int kBins = 81;
    std::atomic<uint32_t> bins[kBins];
    void add(double ms) { bins[ms < 0 ? 0 : ms >= 20 ? kBins - 1 : (int)(ms * 4)].fetch_add(1, std::memory_order_relaxed); }
    // Takes the counts (and empties them): how many, and the time p of them came within
    uint32_t take(uint32_t (&out)[kBins])
    {
        uint32_t n = 0;
        for (int i = 0; i < kBins; i++) n += out[i] = bins[i].exchange(0);
        return n;
    }
    static double percentile(const uint32_t (&b)[kBins], uint32_t n, double p)
    {
        uint32_t want = (uint32_t)(p * n), seen = 0;
        for (int i = 0; i < kBins; i++)
            if ((seen += b[i]) > want) return (i + 1) * 0.25;
        return kBins * 0.25;
    }
};
PresentTimes g_present_minute, g_present_recent;

// The hold (before_present): how long after its tick a Present waits, QueryPerformanceCounter units (0: no hold), and
// whether every Present waits so or only those of frames sent early (decide_hold)
std::atomic<int64_t> g_hold{0};
std::atomic<bool> g_hold_all{true};

// Low-latency present (present_before_tick, early_shown). The clock thread publishes, for the last tick of a followed
// display, the first refresh after it, the same from the tick, and the refresh period (QueryPerformanceCounter; 0: not
// followed, the refreshes unknown); the minute's counts
std::atomic<int64_t> g_early_refresh{0}, g_early_first{0}, g_early_period{0};
std::atomic<uint32_t> g_early_frames, g_early_gated, g_early_switches, g_early_drops;
std::atomic<uint32_t> g_early_falls; // every fall back so far (the frame delay backs off on one)
std::atomic<bool> g_unfixed{false};  // the display keeps no fixed refresh (Impl::no_fixed_refresh, every 2 s)
std::atomic<bool> g_early_now{false}; // frames go early now (the gate, render thread; the frame delay reads it)
int64_t g_last_present; // render thread: the last Present's time (before_present)

// The gate (render thread only). A frame goes before its tick when it is ready `margin` before the first refresh after
// that tick. The margin covers what follows the Present call (the GPU's last work, the compositor's latch): 4 ms by
// default (2.3.0; 1-2 repeats in 150 s at 60 Hz in exclusive fullscreen). With present statistics it is learned from
// what reached the screen: an early frame shown later than early frames are, after being presented less than 3 ms
// before its deadline, widens it to 1 ms more than that frame had; 60 early frames on time within 1 ms of the deadline
// narrow it 0.25 ms. One margin a path (exclusive fullscreen, a window by flip): their latches differ. 2.2.35 learned the
// same from the screen (407583b, 78cffc5): 80-87% of frames early in a 60 Hz window, none shown twice or lost.
//
// Back-off (2.2.35, 78cffc5): falling back within 600 frames of going early again doubles the frames in a row that must
// have made it before the next return (120 .. 7680); 1800 frames early bring it back to 120. Each return costs a picture
// (Drop, or the compositor's), and in borderless fullscreen on the Iris Xe the gate went back and forth 11 times a minute.
//
// Whether going early helps at all: each frame's refresh on the screen, counted from the tick it was drawn after, early
// frames against frames that waited. Early must be a quarter refresh sooner on average (half was too strict: 0.45 sooner,
// 7.5 ms, was turned off on the RTX 3060 in exclusive fullscreen, 2026-11-30), or frames wait for their tick for
// 60 s, then 2, 4, 8, 15 min while it still does not help (each try costs a picture): with a screen
// capture running (Desktop Duplication, as recording software does) exclusive fullscreen's early frames were shown no
// sooner (Present to screen 28.8 -> 44.3 ms, Iris Xe, 2026-11-30), only with repeats.
struct EarlyGate {
    static constexpr double kStart = 0.004, kLeast = 0.0005;
    bool early = true;       // frames go early (else they wait for their tick until `need` in a row would have made it)
    uint32_t would_make = 0; // frames in a row, waiting, that were ready by the deadline
    uint32_t need = 120, since_return = 0; // the back-off
    int64_t off_until = 0;   // no frame goes early before this time (QueryPerformanceCounter): it did not help
    int off_for = 60;        // s, the next time it does not help (doubled each time, 15 min at most)
    double avg_early = 0, avg_wait = 0; // refreshes from the first after the drawing tick to the one shown at, averaged
    uint32_t n_early = 0, n_wait = 0;
    std::atomic<double> margin[2] = {{kStart}, {kStart}}; // s: exclusive fullscreen, a window by flip (the log reads it)
    int path = 0;
    // what the screen said since the swap chain started (present_stats::restart)
    int lowest = 1 << 30; // the fewest refreshes after the first refresh after its tick that an early frame was shown at
    uint32_t judged = 0, close_calls = 0;
    // the minute's counts (the clock thread's log takes them)
    std::atomic<uint32_t> on_time{0}, late{0}, late_close{0}, never{0};
    void forget()
    {
        early = true;
        would_make = 0;
    }
    void fall_back()
    {
        if (!early) return;
        early = false;
        would_make = 0;
        g_early_falls.fetch_add(1, std::memory_order_relaxed);
        if (since_return < 600) need = std::min(7680u, need * 2);
        g_early_switches.fetch_add(1, std::memory_order_relaxed);
    }
} g_gate;

// D3DKMT (gdi32): the display controller's scanline for a GDI display, read without waiting
typedef UINT KmtHandle;
struct KmtOpenFromName { WCHAR DeviceName[32]; KmtHandle hAdapter; LUID AdapterLuid; UINT VidPnSourceId; };
struct KmtClose { KmtHandle hAdapter; };
struct KmtScanLine { KmtHandle hAdapter; UINT VidPnSourceId; BOOLEAN InVerticalBlank; UINT ScanLine; };
using KmtOpenFn = LONG(APIENTRY *)(KmtOpenFromName *);
using KmtCloseFn = LONG(APIENTRY *)(KmtClose *);
using KmtScanFn = LONG(APIENTRY *)(KmtScanLine *);

struct Qpc {
    LARGE_INTEGER f, t0;
    Qpc() { QueryPerformanceFrequency(&f), QueryPerformanceCounter(&t0); }
    double now() const
    {
        LARGE_INTEGER c;
        QueryPerformanceCounter(&c);
        return (double)(c.QuadPart - t0.QuadPart) / f.QuadPart;
    }
    int64_t ticks(double s) const { return t0.QuadPart + (int64_t)(s * f.QuadPart); }
    double seconds(int64_t ticks) const { return (double)(ticks - t0.QuadPart) / f.QuadPart; }
};

// The desktop compositor's last vblank (DwmGetCompositionTimingInfo: no wait). It is updated in exclusive fullscreen
// too (2026-11-26, Iris Xe). Only when its refresh is the display's: with several monitors it is the compositor's own
// clock.
class CompositorTiming {
public:
    CompositorTiming()
    {
        HMODULE m = LoadLibraryW(L"dwmapi.dll");
        get_ = m ? (Get)GetProcAddress(m, "DwmGetCompositionTimingInfo") : nullptr;
    }
    bool available() const { return get_ != nullptr; }
    bool last_vblank(const Qpc &q, double period, double *t)
    {
        DWM_TIMING_INFO ti = {};
        ti.cbSize = sizeof ti;
        if (!get_ || FAILED(get_(nullptr, &ti)) || !ti.qpcRefreshPeriod || !ti.qpcVBlank) return false;
        double p = (double)ti.qpcRefreshPeriod / q.f.QuadPart;
        if (std::fabs(p - period) > period * 0.005) return false;
        if (ti.qpcVBlank == last_) return false; // the same vblank again: it says nothing new, and a stalled one must not
        last_ = ti.qpcVBlank;                    // keep the grid alive
        *t = q.seconds((int64_t)ti.qpcVBlank);
        return true;
    }

private:
    using Get = HRESULT(WINAPI *)(HWND, DWM_TIMING_INFO *);
    Get get_ = nullptr;
    UINT64 last_ = 0;
};

// The display the game's window is on: its nominal timing and its scanline
class Display {
public:
    Display()
    {
        HMODULE g = GetModuleHandleW(L"gdi32.dll");
        open_ = g ? (KmtOpenFn)GetProcAddress(g, "D3DKMTOpenAdapterFromGdiDisplayName") : nullptr;
        close_ = g ? (KmtCloseFn)GetProcAddress(g, "D3DKMTCloseAdapter") : nullptr;
        scan_ = g ? (KmtScanFn)GetProcAddress(g, "D3DKMTGetScanLine") : nullptr;
    }
    ~Display() { close(); }

    // Whether the monitor's current mode (size, refresh, depth) differs from the one update last saw
    bool mode_changed(HMONITOR mon) const
    {
        MONITORINFOEXW mi = {};
        mi.cbSize = sizeof mi;
        DEVMODEW dm = {};
        dm.dmSize = sizeof dm;
        if (!mon || !GetMonitorInfoW(mon, &mi) || !EnumDisplaySettingsW(mi.szDevice, ENUM_CURRENT_SETTINGS, &dm)) return true;
        return dm.dmPelsWidth != mode_.dmPelsWidth || dm.dmPelsHeight != mode_.dmPelsHeight ||
               dm.dmDisplayFrequency != mode_.dmDisplayFrequency || dm.dmBitsPerPel != mode_.dmBitsPerPel;
    }
    // The monitor's GDI name and timing (QueryDisplayConfig, ~0.1-0.3 ms); the scanline handle follows the name
    void update(HMONITOR mon)
    {
        MONITORINFOEXW mi = {};
        mi.cbSize = sizeof mi;
        if (!mon || !GetMonitorInfoW(mon, &mi)) {
            timing_ = Timing{};
            return;
        }
        timing_ = query_timing(mi.szDevice);
        mode_.dmSize = sizeof mode_;
        if (!EnumDisplaySettingsW(mi.szDevice, ENUM_CURRENT_SETTINGS, &mode_)) mode_ = DEVMODEW{};
        if (wcscmp(mi.szDevice, name_)) {
            close();
            wcscpy_s(name_, mi.szDevice);
            if (open_ && scan_ && !g_cfg.no_scanline) {
                KmtOpenFromName o = {};
                wcscpy_s(o.DeviceName, mi.szDevice);
                LONG st = open_(&o);
                if (st == 0) {
                    adapter_ = o.hAdapter;
                    source_ = o.VidPnSourceId;
                } else {
                    logf("[clock] %ls: no scanline handle (D3DKMTOpenAdapterFromGdiDisplayName 0x%08lx)", name_, st);
                }
            }
        }
    }
    // The scanline now; t is the middle of the call (it takes ~60 us)
    bool read(const Qpc &q, double *t, bool *in_vblank, uint32_t *line)
    {
        if (!adapter_) return false;
        KmtScanLine s = {adapter_, source_};
        double a = q.now();
        LONG st = scan_(&s);
        double b = q.now();
        calls.push_back((float)((b - a) * 1e6));
        if (st != 0) {
            failed++;
            if (failures_++ < 3) logf("[clock] %ls: D3DKMTGetScanLine 0x%08lx", name_, st);
            return false;
        }
        if (b - a > 0.0002) { // preempted in the call (it takes ~60 us): its time says little
            slow++;
            return false;
        }
        *t = (a + b) / 2;
        *in_vblank = s.InVerticalBlank != 0;
        *line = s.ScanLine;
        blank += *in_vblank;
        lowest = std::min(lowest, *line);
        highest = std::max(highest, *line);
        return true;
    }
    // the minute's readings, for the log
    std::vector<float> calls; // us a call
    uint32_t failed = 0, slow = 0, blank = 0, lowest = ~0u, highest = 0;
    void clear_counts()
    {
        calls.clear();
        failed = slow = blank = highest = 0;
        lowest = ~0u;
    }
    const Timing &timing() const { return timing_; }
    const wchar_t *name() const { return name_; }
    uint32_t signal_w() const { return signal_w_; }
    bool readable() const { return adapter_ != 0; }

private:
    Timing query_timing(const wchar_t *gdi_name)
    {
        UINT32 np = 0, nm = 0;
        if (GetDisplayConfigBufferSizes(QDC_ONLY_ACTIVE_PATHS, &np, &nm) != ERROR_SUCCESS) return {};
        paths_.resize(np);
        modes_.resize(nm);
        if (QueryDisplayConfig(QDC_ONLY_ACTIVE_PATHS, &np, paths_.data(), &nm, modes_.data(), nullptr) != ERROR_SUCCESS) return {};
        for (UINT32 i = 0; i < np; i++) {
            DISPLAYCONFIG_SOURCE_DEVICE_NAME sn = {};
            sn.header.type = DISPLAYCONFIG_DEVICE_INFO_GET_SOURCE_NAME;
            sn.header.size = sizeof sn;
            sn.header.adapterId = paths_[i].sourceInfo.adapterId;
            sn.header.id = paths_[i].sourceInfo.id;
            if (DisplayConfigGetDeviceInfo(&sn.header) != ERROR_SUCCESS || wcscmp(sn.viewGdiDeviceName, gdi_name)) continue;
            UINT32 mi = paths_[i].targetInfo.modeInfoIdx;
            if (mi == DISPLAYCONFIG_PATH_MODE_IDX_INVALID || mi >= nm || modes_[mi].infoType != DISPLAYCONFIG_MODE_INFO_TYPE_TARGET)
                return {};
            const auto &v = modes_[mi].targetMode.targetVideoSignalInfo;
            // interlaced and unknown timings: a scanline means something else there
            if (!v.vSyncFreq.Numerator || !v.vSyncFreq.Denominator || !v.totalSize.cy || v.activeSize.cy >= v.totalSize.cy ||
                v.scanLineOrdering != DISPLAYCONFIG_SCANLINE_ORDERING_PROGRESSIVE)
                return {};
            signal_w_ = v.activeSize.cx;
            return Timing{(double)v.vSyncFreq.Denominator / v.vSyncFreq.Numerator, v.totalSize.cy, v.activeSize.cy};
        }
        return {};
    }
    void close()
    {
        if (adapter_ && close_) {
            KmtClose c = {adapter_};
            close_(&c);
        }
        adapter_ = 0;
        name_[0] = 0;
    }

    KmtOpenFn open_;
    KmtCloseFn close_;
    KmtScanFn scan_;
    KmtHandle adapter_ = 0;
    UINT source_ = 0;
    WCHAR name_[32] = {};
    Timing timing_;
    DEVMODEW mode_ = {}; // the monitor's mode when timing_ was read
    uint32_t signal_w_ = 0, failures_ = 0;
    std::vector<DISPLAYCONFIG_PATH_INFO> paths_;
    std::vector<DISPLAYCONFIG_MODE_INFO> modes_;
};

// Sleeps until `until` (seconds on q) without keeping a core busy: this thread runs at time-critical priority, and
// Sleep(0) yields only to threads of its own priority or higher, so the 2.2 loop's last ~2 ms of Sleep(0) a tick (twice a
// tick here) took that core from the game's movie decoder (movie frames shown for 3 refreshes, 2026-11-26). A
// high-resolution waitable timer (Windows 10 1803+) wakes within ~0.5 ms; `precise` then spins the last 0.3 ms with
// pause instructions. Without that timer: Sleep(1) at timeBeginPeriod(1) to 2 ms before, then the same spin.
class Sleeper {
public:
    Sleeper() { timer_ = CreateWaitableTimerExW(nullptr, nullptr, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS); }
    ~Sleeper()
    {
        if (timer_) CloseHandle(timer_);
    }
    bool high_resolution() const { return timer_ != nullptr; }
    void until(const Qpc &q, double t, bool precise)
    {
        const double spin = precise ? 0.0003 : 0;
        for (;;) {
            double left = t - q.now() - spin;
            if (left <= 0) break;
            if (timer_) {
                LARGE_INTEGER due;
                due.QuadPart = -(LONGLONG)(left * 1e7); // relative, 100 ns units
                if (SetWaitableTimer(timer_, &due, 0, nullptr, nullptr, FALSE)) {
                    WaitForSingleObject(timer_, 1000);
                    continue;
                }
            }
            if (left > 0.002) Sleep(1);
            else break;
        }
        while (q.now() < t) YieldProcessor();
    }

private:
    HANDLE timer_ = nullptr;
};

// Keeps the desktop compositor composing at every refresh while the game shows in a window or borderless: when frames
// come every other refresh (the 30 fps movies), DWM idles in between and, woken by the next Present, now and then took
// it a refresh late -- 31 movie frames in 20 s shown for 3 refreshes; with a DwmFlush loop running beside the game, 0,
// as with the 2.2 clock, whose tick was DwmFlush (2026-11-26, Iris Xe, 60 Hz). Its own thread: only it waits.
class CompositorKeeper {
public:
    CompositorKeeper()
    {
        HMODULE m = LoadLibraryW(L"dwmapi.dll");
        flush_ = m ? (Flush)GetProcAddress(m, "DwmFlush") : nullptr;
        wake_ = CreateEventW(nullptr, FALSE, FALSE, nullptr);
        if (flush_ && wake_) CloseHandle(CreateThread(nullptr, 0, &CompositorKeeper::run, this, 0, nullptr));
    }
    void keep(bool on)
    {
        if (on == on_.load()) return;
        on_ = on;
        if (on) SetEvent(wake_);
    }

private:
    using Flush = HRESULT(WINAPI *)();
    static DWORD WINAPI run(void *p)
    {
        auto *k = (CompositorKeeper *)p;
        for (;;) {
            if (!k->on_.load()) {
                WaitForSingleObject(k->wake_, INFINITE);
                continue;
            }
            if (FAILED(k->flush_())) Sleep(16); // no composition (minimised, a session without DWM)
        }
    }
    Flush flush_ = nullptr;
    HANDLE wake_ = nullptr;
    std::atomic<bool> on_{false};
};

} // namespace

struct Ticker::Impl {
    Qpc q;
    Sleeper sleeper;
    CompositorKeeper keeper;
    Clock clock;
    Display display;
    CompositorTiming compositor;
    double due = 0, mid = 0, rot = 0;
    uint32_t ticks = 0;
    HMONITOR monitor = nullptr;
    bool exclusive = false;
    // what the log last said
    State said_state = State::Free;
    std::string said_reason;
    int said = 0;
    // the minute's figures
    double minute_from = 0;
    uint32_t minute_ticks = 0, minute_following = 0, minute_late = 0;
    std::vector<float> errors, wakes; // phase errors while following; how late each tick woke, us
    bool holding = false; // the variable-refresh hold, as the log last said
    bool unfixed_last_minute = false; // no_fixed_refresh, as the last minute's counts said

    // Readings of where the display is: its scanline and the compositor's last vblank, each to its own grid
    void sample()
    {
        double t;
        bool vb;
        uint32_t line;
        if (display.read(q, &t, &vb, &line)) clock.sample(t, vb, line);
        if (compositor.last_vblank(q, display.timing().period, &t)) clock.vblank_at(t);
    }
    // Every 2 s: whether Presents are held, and to what 97% of them took after their tick plus 0.5 ms (1.5-8 ms). Held
    // where the screen may refresh when a frame comes, which is where it cannot be followed: a display seen following our
    // ticks (variable refresh), or a refresh above 61 Hz that is no multiple of ~60 (144, 165 Hz). There a variable
    // refresh rate shows each frame as it is presented (G-SYNC at 165 Hz: 30% of frames 16.2-17.2 ms apart, the rest
    // 13-20 ms, 2026-11-26); a fixed one shows them unevenly whatever is done, and the hold costs ~4 ms of latency. By
    // default exclusive and borderless fullscreen switch such screens to 60 Hz and are followed (display_refresh.cpp):
    // the hold is for windows and for players who keep the high refresh. (A check of the scanline's share in the
    // blanking was tried first: it flapped around its threshold and never saw G-SYNC in a window.)
    void decide_hold()
    {
        uint32_t b[PresentTimes::kBins];
        const uint32_t presents = g_present_recent.take(b);
        const Timing &tm = display.timing();
        const bool unfollowable = tm.period > 0 && 1 / tm.period > 61 && !clock.refreshes();
        // Not in exclusive fullscreen without vsync: a player who turned vsync off wants the least latency, and there the
        // hold gave a fixed 165 Hz screen 6 ms more of it for nothing (2026-11-26)
        const bool tearing = exclusive && !g_cfg.vsync;
        // Low-latency present does not turn it off: a frame that goes before its tick is held from the tick before
        // (before_present), as evenly and a tick sooner; a frame that waits for its tick is held from it
        const bool wait = !tearing &&
                          (clock.state() == State::FollowsUs || (clock.state() == State::Free && unfollowable));
        // G-SYNC / FreeSync at a rate the clock could follow (60 Hz modes): the display keeps no fixed refresh, yet frames that
        // wait for their tick are shown evenly as they are (presented right after it: 97.9-99.8% of gaps within 1 ms, RTX 3060,
        // 2026-11-30); frames sent early come when drawn, and are held
        g_unfixed.store(no_fixed_refresh());
        const bool early_only = !wait && !tearing && g_cfg.present_early && g_unfixed.load();
        double ms = 0;
        if ((wait || early_only) && presents >= 30) ms = std::min(8.0, std::max(1.5, PresentTimes::percentile(b, presents, 0.97) + 0.5));
        else if (wait || early_only) ms = holding ? (double)g_hold.load() / q.f.QuadPart * 1000 : 0; // too few frames: as it was
        g_hold.store((int64_t)(ms / 1000 * q.f.QuadPart));
        g_hold_all.store(!early_only);
        const bool hold = ms > 0;
        if (hold != holding && said++ < 200) {
            if (hold) logf("[clock] Presents held %.2f ms after their tick (a refresh that may follow the frames%s)", ms,
                           early_only ? "; frames sent early only" : "");
            else logf("[clock] Presents no longer held");
        }
        holding = hold;
        update_frame_delay(b, presents);
    }
    // Frame delay (tests, --frame-delay; not proven yet): the tick later after the vblank while frames go early, so the game
    // starts its frame and reads the pad later and the frame, sent early, still makes the refresh before its tick; the
    // game's speed does not change. A frame that waits for its tick must not get it: a later tick leaves its last work less
    // of the refresh (2.3.0: 2 -> 4.2 ms after the vblank, 6 -> 77 pictures shown twice in 150 s; 2026-11-30, the delay at
    // 5 ms while the gate had stopped going early: 5 -> 37 in 150 s).
    // - The ceiling, every 2 s: what the frame leaves -- the refresh, less the usual phase, the margin the gate learned, what
    //   97% of frames take after their tick and 1 ms; through a queue of flips, on a followed fixed refresh, one tick a
    //   refresh. It rises 0.5 ms each 2 s, drops to that at once, and on a fall back of the gate drops 2 ms and waits 30 s.
    // - The delay itself, each tick (step_frame_delay): towards the ceiling while the gate sends frames early, towards 0 as
    //   soon as it does not, 1 ms a tick down and 0.25 up. The tick is moved by as much directly, with the phase the clock
    //   aims at: pulled in by the clock's loop instead it took ~2 s and the error it saw meanwhile (5 ms) is what tells a
    //   display following our frames (FollowsUs, after 4 s), and frames waited on a late tick all that time.
    // On the RTX 3060 no setting kept frames going early long enough to show what it gives: off until measured where they do.
    double delay_cap = 0, delay_now = 0, calm_until = 0;
    uint32_t falls_seen = 0;
    void update_frame_delay(const uint32_t (&b)[PresentTimes::kBins], uint32_t presents)
    {
        const host3d::PresentationState ps = host3d::presentation();
        const int path = ps == host3d::PresentationState::ExclusiveFlip && g_cfg.vsync ? 0
                         : ps == host3d::PresentationState::WindowedFlip && present_stats::live() ? 1 : -1;
        const bool on = g_cfg.present_early && g_cfg.frame_delay && !g_cfg.tick_phase_ms && path >= 0 &&
                        clock.state() == State::Following && clock.refreshes() == 1 && !no_fixed_refresh();
        const double now = q.now();
        if (!on) {
            delay_cap = 0;
            return;
        }
        const uint32_t falls = g_early_falls.load();
        if (falls != falls_seen) {
            falls_seen = falls;
            delay_cap = std::max(0.0, delay_cap - 0.002);
            calm_until = now + 30;
            return;
        }
        if (presents < 30) return;
        const double p = clock.display_period();
        const double ready = PresentTimes::percentile(b, presents, 0.97) / 1000;
        const double target = std::max(0.0, std::min(p / 2, p - Clock::phase_for(p) - g_gate.margin[path].load() - ready - 0.001));
        if (target < delay_cap) delay_cap = target;
        else if (now >= calm_until) delay_cap = std::min(target, delay_cap + 0.0005);
    }
    // Each tick, after the next one is scheduled: the delay a step towards where the gate's state wants it, the next tick
    // moved by the step and the phase aimed at with it (the clock sees no error from it)
    void step_frame_delay()
    {
        const double want = g_early_now.load() ? delay_cap : 0;
        const double step = std::max(-0.001, std::min(0.00025, want - delay_now));
        if (step == 0) return;
        delay_now += step;
        due += step;
        clock.phase = tick_phase();
    }
    // The phase the clock aims at: a test's, 1 ms before the vblank without vsync in exclusive fullscreen (the tear in the
    // blanking), the usual one plus the frame delay, or the usual one (0: Clock::phase_for)
    double tick_phase() const
    {
        return g_cfg.tick_phase_ms ? g_cfg.tick_phase_ms / 1000
               : exclusive && !g_cfg.vsync ? -0.001
               : delay_now > 0 ? Clock::phase_for(clock.display_period()) + delay_now
                                : 0;
    }
    // Low-latency present's deadline, each tick: while following, the first refresh after the tick (from the grid
    // followed) and the period
    void publish_refreshes(double tick)
    {
        // no fixed refresh (G-SYNC at 60 Hz): "following" is the display's refreshes after our own frames, no deadline there
        const bool following = clock.state() == State::Following && !no_fixed_refresh();
        const Grid &grid = clock.grid(clock.source());
        const double next = following ? tick - grid.since_vblank(tick) + grid.period() : 0;
        g_early_refresh.store(following ? q.ticks(next) : 0);
        g_early_first.store(following ? q.ticks(next) - q.ticks(tick) : 0);
        g_early_period.store(following ? (int64_t)(grid.period() * q.f.QuadPart) : 0);
    }
    const char *phase_source() const { return clock.source() == Source::Scanline ? "scanline" : "compositor"; }
    // What to look at again: the window's monitor and exclusive fullscreen (every 15 ticks); also the monitor's current
    // mode (EnumDisplaySettings, a few us; every 2 s); or the full timing whatever the mode says (every 30 s: a 59.94 Hz
    // mode and a 60 Hz one may both be listed as 60). The full query (QueryDisplayConfig: 0.2-0.5 ms here, more with docks
    // or many monitors) runs on this time-critical thread, so only when something changed.
    enum class Recheck { Window, Mode, Full };
    void update_display(Recheck what)
    {
        HWND w = host3d::window();
        HMONITOR m = w ? MonitorFromWindow(w, MONITOR_DEFAULTTONEAREST) : MonitorFromPoint({0, 0}, MONITOR_DEFAULTTOPRIMARY);
        bool ex = host3d::exclusive();
        const bool was_exclusive = exclusive;
        exclusive = ex; // tick_phase reads it
        clock.phase = tick_phase();
        if (what != Recheck::Full && m == monitor && ex == was_exclusive && !(what == Recheck::Mode && display.mode_changed(m))) return;
        monitor = m;
        display.update(m);
        clock.set_timing(display.timing());
    }
    // Neither grid holds: both started again 10 times or more in a minute (this minute so far, or the last one). A fixed
    // refresh did so 0-1 times; G-SYNC on the RTX 3060 at 60 Hz 22-142 times (2026-11-30): the display refreshes when a
    // frame comes, and the readings fit a grid only for a few seconds when the frames come evenly. The clock then follows
    // its own frames now and then and goes back to the timer (as since 2.3.0); the screen stays even (97.9-99.8% of gaps
    // within 1 ms), so only the log says so. The scanline alone is not enough: on the Iris Xe it went off its grid for a
    // while after exclusive mode changes while the compositor's held.
    bool no_fixed_refresh() const
    {
        const Grid &gs = clock.grid(Source::Scanline), &gc = clock.grid(Source::Compositor);
        return unfixed_last_minute || (gs.restarts >= 10 && gc.restarts >= 10);
    }
    std::string free_reason() const
    {
        char b[160];
        const Timing &tm = display.timing();
        if (g_cfg.timer_vblank) return "the fixed clock is asked (black.ini timer_vblank)";
        if (g_cfg.background && !g_cfg.display_vblank) return "--background";
        if (clock.state() == State::FollowsUs) return "the display's refreshes follow the presents (variable refresh)";
        if (!display.readable() && !compositor.available()) return "neither the scanline nor the compositor's timing can be read";
        if (tm.period <= 0) return "the display's timing is unknown";
        if (!clock.refreshes()) {
            snprintf(b, sizeof b, "%.3f Hz is no whole multiple of a rate near 59.94 Hz", 1 / tm.period);
            return b;
        }
        if (no_fixed_refresh()) return "the display keeps no fixed refresh: its refreshes follow the frames (G-SYNC / FreeSync)";
        return "no steady reading of the display's vblanks (scanline or compositor)";
    }
    void note_state()
    {
        State s = clock.state();
        std::string reason = s == State::Following ? "" : free_reason();
        if (s == said_state && reason == said_reason) return;
        said_state = s;
        said_reason = reason;
        if (said++ >= 200) return;
        if (s == State::Following) {
            const double p = clock.display_period();
            logf("[clock] following %ls by its %s: %.4f Hz (%u lines, %u shown), a tick every %d refresh%s = %.4f Hz, %.2f ms after its "
                 "vblank%s%s",
                 display.name(), phase_source(), 1 / p, display.timing().vtotal, display.timing().vactive, clock.refreshes(),
                 clock.refreshes() > 1 ? "es" : "", 1 / (clock.refreshes() * p), 1000 * clock.target_phase(p),
                 exclusive ? " (exclusive)" : "",
                 no_fixed_refresh() ? "; the display keeps no fixed refresh (G-SYNC / FreeSync): these are its refreshes after our frames" : "");
        } else {
            logf("[clock] free 59.94 Hz timer: %s%s", reason.c_str(), exclusive ? " (exclusive)" : "");
        }
    }
    void minute(double now)
    {
        if (now - minute_from < 60) return;
        auto pct = [](std::vector<float> &v, double p) {
            if (v.empty()) return 0.0f;
            std::nth_element(v.begin(), v.begin() + (size_t)(p * (v.size() - 1)), v.end());
            return v[(size_t)(p * (v.size() - 1))];
        };
        logf("[clock] last %.0f s: %u ticks = %.4f Hz, %u following (phase error median %.0f us, 99%% %.0f, max %.0f); woke late "
             "median %.0f us, 99%% %.0f, max %.0f; %u more than a tick behind",
             now - minute_from, minute_ticks, minute_ticks / (now - minute_from), minute_following, pct(errors, 0.5),
             pct(errors, 0.99), pct(errors, 1.0), pct(wakes, 0.5), pct(wakes, 0.99), pct(wakes, 1.0), minute_late);
        uint32_t bins[PresentTimes::kBins];
        if (uint32_t gated = g_early_gated.exchange(0))
            logf("[clock] low-latency present: %u of %u frames before their tick, %u switches, %u dropped going back to early; margin %.2f ms "
                 "(exclusive), %.2f ms (window); frame delay %.1f ms; on the screen: %u on time, %u late (%u close to the deadline), %u never "
                 "shown",
                 g_early_frames.exchange(0), gated, g_early_switches.exchange(0), g_early_drops.exchange(0), g_gate.margin[0].load() * 1000,
                 g_gate.margin[1].load() * 1000, delay_now * 1000,
                 g_gate.on_time.exchange(0), g_gate.late.exchange(0), g_gate.late_close.exchange(0), g_gate.never.exchange(0));
        if (uint32_t presents = g_present_minute.take(bins))
            logf("[clock] Presents: %u, after their tick (before any hold) median %.2f ms, 90%% %.2f, 99%% %.2f, %u over 20 ms%s",
                 presents, PresentTimes::percentile(bins, presents, 0.5), PresentTimes::percentile(bins, presents, 0.9),
                 PresentTimes::percentile(bins, presents, 0.99), bins[PresentTimes::kBins - 1], holding ? "; held" : "");
        const Grid &gs = clock.grid(Source::Scanline), &gc = clock.grid(Source::Compositor);
        const bool unfixed = gs.restarts >= 10 && gc.restarts >= 10;
        logf("[clock] scanline: %zu calls (median %.0f us, 99%% %.0f), %u failed, %u too slow, %u in the blanking, lines %u-%u, "
             "%u on its grid, %u off, %u restarts; compositor: %u on its grid, %u off, %u restarts; following the %s%s",
             display.calls.size(), pct(display.calls, 0.5), pct(display.calls, 0.99), display.failed, display.slow, display.blank,
             display.lowest == ~0u ? 0 : display.lowest, display.highest, gs.hits, gs.offs, gs.restarts, gc.hits, gc.offs,
             gc.restarts, clock.state() == State::Following ? phase_source() : "timer",
             unfixed ? "; neither grid holds: the display keeps no fixed refresh (G-SYNC / FreeSync)" : "");
        unfixed_last_minute = unfixed;
        display.clear_counts();
        clock.clear_grid_counts();
        minute_from = now;
        minute_ticks = minute_following = minute_late = 0;
        errors.clear();
        wakes.clear();
    }
};

Ticker::Ticker() : d(new Impl)
{
    timeBeginPeriod(1);
    d->clock.allow_follow(!g_cfg.timer_vblank && !(g_cfg.background && !g_cfg.display_vblank));
    double a = d->q.now();
    d->update_display(Impl::Recheck::Full);
    logf("[clock] display %ls: %.4f Hz, %u of %u lines shown, scanline %s (read in %.2f ms); %s timer", d->display.name(),
         d->display.timing().period > 0 ? 1 / d->display.timing().period : 0.0, d->display.timing().vactive,
         d->display.timing().vtotal, d->display.readable() ? "readable" : "not readable", (d->q.now() - a) * 1000,
         d->sleeper.high_resolution() ? "high-resolution" : "1 ms");
    d->due = d->mid = d->minute_from = d->q.now();
    d->note_state();
}

int64_t Ticker::wait()
{
    if (d->mid > d->q.now()) { // a reading in the middle of the tick: right after it may always fall in the blanking
        d->sleeper.until(d->q, d->mid, false);
        d->sample();
    }
    d->sleeper.until(d->q, d->due, true);
    double now = d->q.now();
    d->wakes.push_back((float)((now - d->due) * 1e6));
    if (now - d->due > d->clock.tick_period()) { // more than a tick behind (the PC stalled): start again from now
        d->due = now;
        d->minute_late++;
    }
    return d->q.ticks(d->due);
}

void Ticker::after_tick()
{
    Impl &m = *d;
    m.sample();
    if (++m.ticks % 120 == 0) {
        m.update_display(m.ticks % 1800 == 0 ? Impl::Recheck::Full : Impl::Recheck::Mode);
        m.decide_hold();
    } else if (m.ticks % 15 == 0) {
        m.update_display(Impl::Recheck::Window);
    }
    const double prev = m.due;
    m.publish_refreshes(prev);
    m.due = m.clock.next(prev);
    m.step_frame_delay();
    m.rot = m.rot + 0.2 < 1 ? m.rot + 0.2 : m.rot - 0.8;
    m.mid = prev + (0.15 + 0.7 * m.rot) * (m.due - prev);
    g_tick_period.store(m.due - prev);
    m.minute_ticks++;
    if (m.clock.state() == State::Following) {
        m.minute_following++;
        m.errors.push_back((float)(std::fabs(m.clock.error()) * 1e6));
    }
    m.keeper.keep(m.clock.state() == State::Following && !m.exclusive);
    m.note_state();
    m.minute(prev);
}

double tick_period() { return g_tick_period.load(); }
bool display_keeps_fixed_refresh() { return !g_unfixed.load(); }

namespace {
const Qpc &render_qpc()
{
    static const Qpc q;
    return q;
}
// The path a frame takes to the screen, for the gate: 0 exclusive fullscreen with vsync, 1 a window by flip whose
// statistics come (where they do not, nothing would tell a missed frame: the compositor would drop it unseen), -1 one
// where no frame goes early (a window by COPY, exclusive fullscreen without vsync)
int early_path()
{
    switch (host3d::presentation()) {
    case host3d::PresentationState::ExclusiveFlip: return g_cfg.vsync ? 0 : -1;
    case host3d::PresentationState::WindowedFlip: return present_stats::live() ? 1 : -1;
    default: return -1;
    }
}
} // namespace

Early present_before_tick(int64_t now)
{
    EarlyGate &g = g_gate;
    const int path = early_path();
    if (path < 0) { // the gate's history belongs to one queue of flips: leaving it (Alt+Enter, vsync off) forgets it
        g.forget();
        g_early_now.store(false);
        return Early::Wait;
    }
    g.path = path;
    g_early_gated.fetch_add(1, std::memory_order_relaxed);
    const int64_t refresh = g_early_refresh.load();
    const Qpc &q = render_qpc();
    // not followed: no refresh to make, the frame goes now (held where the screen refreshes as frames come)
    const bool makes = now >= g.off_until && (!refresh || now < refresh - (int64_t)(g.margin[path].load() * q.f.QuadPart));
    if (g.early && !makes) {
        g.fall_back();
    } else if (!g.early) {
        g.would_make = makes ? g.would_make + 1 : 0;
        if (g.would_make >= g.need) {
            g.early = true;
            g.since_return = 0;
            g_early_switches.fetch_add(1, std::memory_order_relaxed);
        }
    }
    g_early_now.store(g.early);
    if (!g.early) return Early::Wait;
    if (++g.since_return == 1800) g.need = 120;
    g_early_frames.fetch_add(1, std::memory_order_relaxed);
    // exclusive fullscreen: the last Present after this tick's refresh began is shown at the next one at the soonest, and
    // this frame would queue behind it (frame_clock.h)
    const int64_t period = g_early_period.load();
    if (path == 0 && refresh && period && g_last_present > refresh - period) {
        g_early_drops.fetch_add(1, std::memory_order_relaxed);
        return Early::Drop;
    }
    return Early::Now;
}

void frame_shown(int64_t sent, int64_t shown, bool early)
{
    EarlyGate &g = g_gate;
    // the first refresh after a tick, from the tick: the last tick's, as good as the frame's own on a followed display
    const int64_t first = g_early_first.load(), period = g_early_period.load();
    if (early_path() != g.path || !first || !period) return; // judged against a followed display only
    const Qpc &q = render_qpc();
    // A frame that waited was drawn after the tick before the one it waited for
    const int64_t drawn = early ? 0 : -(int64_t)(g_tick_period.load() * q.f.QuadPart);
    if (shown) {
        const double at = (double)(shown - drawn - first) / period; // refreshes after the first one after the drawing tick
        double &avg = early ? g.avg_early : g.avg_wait;
        uint32_t &n = early ? g.n_early : g.n_wait;
        avg = n++ ? avg + (at - avg) / 32 : at;
        if (early && g.n_early >= 120 && g.n_wait >= 120 && g.avg_early > g.avg_wait - 0.25) {
            logf("[clock] low-latency present: early frames reached the screen %.2f refreshes after the first one after their tick, "
                 "frames that waited %.2f: no sooner here; frames wait for their tick for %d s", g.avg_early, g.avg_wait, g.off_for);
            g.off_until = q.ticks(q.now()) + g.off_for * q.f.QuadPart;
            g.off_for = std::min(900, g.off_for * 2);
            g.n_early = 0;
            g.fall_back();
            return;
        }
    }
    if (!early) return;
    const double before = (double)(first - sent) / q.f.QuadPart; // how long before that refresh the frame was presented
    double margin = g.margin[g.path].load();
    bool on_time = false;
    if (shown) {
        const int at = (int)std::floor((double)(shown - first) / period + 0.5); // refreshes after the first one
        g.lowest = std::min(g.lowest, at);
        on_time = at <= g.lowest;
    }
    const bool learn = ++g.judged > 120; // the fewest refreshes are known by then
    if (on_time) {
        g.on_time++;
        if (learn && before < margin + 0.001 && ++g.close_calls >= 60) {
            g.margin[g.path].store(std::max(EarlyGate::kLeast, margin - 0.00025));
            g.close_calls = 0;
        }
        return;
    }
    (shown ? g.late : g.never)++;
    if (learn && before < margin + 0.003) { // presented close to the deadline: the margin was too small
        g.late_close++;
        g.margin[g.path].store(std::min((double)first / q.f.QuadPart - 0.001, std::max(margin, before + 0.001)));
        g.close_calls = 0;
    }
    g.fall_back(); // late for another reason (a load, a hitch) too: wait for the tick until frames make it again
}

void early_restart()
{
    g_gate.lowest = 1 << 30;
    g_gate.judged = g_gate.close_calls = g_gate.n_early = g_gate.n_wait = 0;
    g_gate.off_until = 0;
    g_gate.off_for = 60;
}

void before_present(int64_t tick, bool early)
{
    const Qpc &q = render_qpc();
    const int64_t now = q.ticks(q.now());
    g_last_present = now;
    const double ms = (now - tick) * 1000.0 / q.f.QuadPart;
    g_present_minute.add(ms);
    g_present_recent.add(ms);
    const int64_t hold = early || g_hold_all.load() ? g_hold.load() : 0;
    if (!hold) return;
    // At tick + hold, also on a fixed refresh. Aligned there to the display's grid instead (the Present just after the
    // refresh before the one tick + hold aims at, 2 ms for the compositor's latch) it was worse on the Iris Xe at 165 Hz
    // (2026-11-30, A/B in one batch, 60 s each): frames shown on an odd refresh 0.3% -> 2.1% in exclusive fullscreen,
    // Present to screen median 8.3 -> 9.8 ms; in a window 0.3% -> 0.4%, 6.8 -> 8.8 ms. The GPU's last work after the
    // Present needs more than what was left of the refresh.
    const int64_t release = tick + hold;
    if (release <= now) return;
    thread_local Sleeper sleeper; // the game's render thread: its own timer
    sleeper.until(q, q.seconds(release), true);
}

} // namespace frame_clock
