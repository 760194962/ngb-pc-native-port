# Smoothness Settings Guide

Applies from 2.3.1 (2.3.0's in the version history). What the picture looks like on each kind of monitor and display mode, and how to set things up.

## In short

- **The game's speed is right with any setting.** On a screen refreshing at 60, 120 or 240 Hz (59.94, 60 and 60.1 Hz all count) the
  game's clock lines up with the screen's refreshes, at most 0.4% from the console's 59.94 Hz (a common 60.008 Hz screen: +0.11%); at
  other refresh rates the clock is a fixed 59.94 Hz. The clock never waits for the screen: no "slow movies" or "stuck at 24 / 40 fps".
- **60 Hz-class screens: a window, borderless and exclusive fullscreen are all even**, each frame shown exactly once. The old extra
  refresh about every 17 s in exclusive fullscreen is gone.
- **144 / 165 Hz screens: borderless and exclusive fullscreen switch the screen to 60 Hz by default**, each frame shown once as well.
- **Latency** (the pad read to the picture on the screen): on a fixed-refresh screen **borderless has the least** (since 2.3.1, when the graphics
  card drives that screen its frames flip straight to it, not through the desktop compositor): iGPU at 60 Hz borderless about 30 ms, exclusive
  fullscreen about 30-61 ms (it may differ from run to run, as Windows presents it), a window about 46 ms. With G-SYNC / FreeSync **exclusive fullscreen has the least**: RTX 3060 about
  17 ms (the screen refreshes as frames come), borderless about 28 ms. No mode shows extra pictures twice or loses any.

## Quick choice

| Monitor | Display mode | V-Sync | 60 Hz in fullscreen | Low-latency present |
|---|---|---|---|---|
| 60 Hz | Borderless (least lag); any | Exclusive: on or off (see below) | No effect | On in a window or exclusive; borderless: off for smoothness (see below) |
| 120 / 240 Hz | Any | Exclusive: on | No effect | Little or no effect |
| 144 / 165 Hz | Borderless or exclusive | Exclusive: on | On (default) | On in a window or exclusive; borderless: off for smoothness (see below) |
| G-SYNC / FreeSync on | Borderless or exclusive, defaults | On or off | On (default, the most even); off to keep the high refresh | On in a window or exclusive; borderless: off for smoothness (see below) |

"No effect" means the setting does nothing in that case.

## What you see

### 60 Hz monitors (59.94 and 60.1 Hz too)

- **Window / borderless / exclusive fullscreen with V-Sync**: the game's clock lines up with the screen; each frame is shown exactly once.
- **Exclusive fullscreen without V-Sync**: it still tears, but the tear is put between refreshes or at the very top or bottom of the
  picture and is hardly ever in the middle (measured: about 66% -> 0.4% of frames). The lowest lag.

### 120 / 240 Hz monitors

- The game's clock takes one step every 2 / 4 refreshes; every frame stays for the same number of refreshes. (Worked out from the design
  and a simulation; not measured on such a screen.)

### 144 / 165 Hz monitors

60 does not divide 144 / 165, so at a fixed refresh rate each frame stays for 3 and then 2 refreshes in turn: a steady judder.

- **Borderless / exclusive fullscreen with "60 Hz in fullscreen" (on by default)**: entering fullscreen switches that monitor to 60 Hz
  at the same size; each frame is shown once. Borderless switches back when minimised, back in a window or when the game exits, and to
  60 Hz again when shown. Costs: about 1.5 s more of black screen at each switch; Alt+Tab away from borderless leaves the desktop at
  60 Hz. Exclusive fullscreen switches only with V-Sync on.
- **Window**: a window cannot change the screen's refresh rate by itself; still 3 / 2. For an even window, set Windows' refresh rate to 60 Hz.

### G-SYNC / FreeSync on

- **Defaults (fullscreen switched to 60 Hz)**: as even as a 60 Hz screen, the most even choice.
- **"60 Hz in fullscreen" off, the high refresh kept**: the screen refreshes as frames come. The game takes a different time to draw
  each frame, so the program sends every frame out at the same time after its step (about 5 ms more lag) and the refreshes come evenly:
  measured, 93% of frame gaps within 16.7 +- 1 ms in exclusive fullscreen, 86% borderless, 80% in a window. Not in exclusive fullscreen
  without V-Sync (the least lag kept there).

## What each setting does

- **Display mode**: window, borderless fullscreen, exclusive fullscreen. Since 2.3.1, when the graphics card drives that screen, a window and
  borderless present by flip (FLIPEX): borderless frames flip straight to the screen (independent flip), the least lag; a window still goes through
  the desktop compositor. On a laptop rendering on the dedicated GPU while the integrated one drives the panel (Optimus), and under Wine, they copy as
  before. The log's `[present]` lines say every minute what reached the screen.
  On a laptop in hybrid mode rendering on the dedicated GPU, a window may hitch once or twice a second: the picture is copied to the
  integrated GPU and composed there. At 60 Hz, 226 pictures were shown twice in 75 s (borderless 30, exclusive 13; the integrated GPU's own
  window 4), while the game's own frame times matched the integrated GPU's: the copy across GPUs. Use borderless or exclusive fullscreen,
  or the laptop's dedicated-GPU-only mode.
- **V-Sync**: exclusive fullscreen only. On: no tearing. Off: on a 60 Hz-class screen the tear is put at the picture's edges; the
  lowest lag. A window and borderless never tear.
- **60 Hz in fullscreen** (was "60 Hz with V-Sync"; still `exclusive_60hz` in `black.ini`): on a 144 / 165 Hz-class screen, borderless
  and exclusive fullscreen (with V-Sync on) switch to 60 Hz. A 60 / 120 / 240 Hz screen is not switched. It never changes the game's speed.
- **Fixed game clock** (the launcher's Play page; `timer_vblank` in `black.ini`; first called "Steady game speed". Off the launcher in
  2.3.1, back in 2.3.1.2 at players' request): the console's fixed 59.94 Hz clock, never lined up with the screen in any mode (on a 60 Hz
  screen a frame shows twice about every 17 s). Since 2.3 the clock never waits on the screen and falls back to a fixed 59.94 Hz by itself
  where it cannot line up (G-SYNC / FreeSync, no readable refresh times, a 75 Hz-class rate), so it is rarely needed. Best off; switch it on
  to rule the lining-up out when something looks wrong, or keep it on if you prefer that rhythm. The game's speed is the console's either way.
- **Low-latency present** (experimental): a finished frame that makes the refresh before its beat goes out at once and reaches the screen a refresh
  sooner; the game's speed is unchanged. From the graphics card's present statistics the program knows at which refresh each frame reached the
  screen: it learns how early a frame must be ready; a frame that would miss waits for the beat as usual, and the more often frames fall back the
  longer they must make it before going early again; when early frames reach the screen no sooner, it stops for a while and tries again later.
  Each display mode's boundary (the pad read to the picture on the screen; iGPU = Iris Xe on a 60 Hz screen, RTX = RTX 3060 with G-SYNC):
  - Window: frames sent early about 46 -> 31 ms at little cost (about 2 pictures a minute); how many go early depends on the scene (iGPU, 150 s:
    91% in the first minute, 37% in the second). Worth turning on.
  - Window with the screen kept at 144 / 165 Hz: iGPU about 23 -> 10-14 ms; RTX with G-SYNC about 22 -> 9 ms, but the frames come less evenly
    (within +-1 ms 78% -> 68%).
  - Exclusive fullscreen with V-Sync (a fixed refresh): Windows may present exclusive fullscreen differently from one run to the next, about 30,
    44 or 61 ms with it off (all seen on one PC). In the slow ones, frames sent early about 44 -> 30 ms; when Windows makes exclusive fullscreen
    fast anyway (about 30 ms), and with recording / streaming software running, early frames reach the screen no sooner and the program stops it
    (common on the iGPU and the RTX 3060: in 150 s often only the first minute went early). Fine to turn on, but do not count on a gain.
  - Borderless: on the iGPU already the mode with the least lag (about 30 ms); on, frames that make it take about 14 ms, but each return from
    waiting to early drops a picture, about 5 a minute: sensitive eyes may see a brief hitch now and then. Keep it off for smoothness; on only for
    the last bit of lag.
  - G-SYNC / FreeSync on: exclusive about 17 -> 4-8 ms, borderless about 28 -> 4-8 ms, the frames as even (RTX: over 99.5% within +-1 ms); with
    "60 Hz in fullscreen" off (the high refresh kept) about 17 -> 4 ms. The program needs about 40 s after the start to tell that the screen
    refreshes as frames come, and sends nothing early before. Worth turning on.
  - A 120 / 240 Hz screen: the first refresh after the beat is only about 7 / 4 ms after it: little or no effect.
  - No effect: exclusive fullscreen without V-Sync (it would put the tear back in the middle); a window or borderless on Optimus' dedicated GPU,
    and Wine (no statistics: a missed frame would go unseen).
  2.3.0's early frames in exclusive fullscreen never reached the screen sooner once one frame had missed (they queued behind the one before); fixed
  in 2.3.1.
- **Alt+Enter**: window -> borderless -> window -> exclusive fullscreen -> window ..., the mode shown at the picture's bottom right;
  the last mode is kept on exit.

## Where the settings are

- Launcher Display page: display mode.
- Launcher Graphics page: V-Sync, 60 Hz in fullscreen, Low-latency present (press Save).

All settings apply from the next start of the game.

## Common questions

**The picture judders**: most visible on a 144 / 165 Hz screen in a window. Use borderless or exclusive fullscreen (keep "60 Hz in
fullscreen" on), or set Windows' refresh rate to 60 Hz.

**The screen goes black when entering or leaving fullscreen**: "60 Hz in fullscreen" switching the display mode, about 1.5 s. Turn it
off if you prefer (a 144 / 165 Hz screen goes back to 3 / 2).

**Exclusive fullscreen without V-Sync tears at the edges when turning the camera**: the tear is kept at the very top or bottom; turn
V-Sync on to never see it.

**The game's speed looks wrong**: send `logs\black.log` to the author; its `[clock]` lines tell what the clock was doing.
