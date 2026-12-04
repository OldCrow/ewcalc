# ewcalc — Linux Frontend

Qt6 Widgets frontend for ewcalc. Consumes `libew` and `ewpresenter`
directly as C++ static libraries — no interop layer required.

## Project structure

```
frontend/linux/
├── CMakeLists.txt     Finds Qt6, imports native libs, lists sources
├── resources/
│   └── diagrams.qrc   Compiles the shared geometry-diagram PNGs into the binary
└── src/
    ├── main.cpp
    ├── MainWindow.h/.cpp      QMainWindow shell: sidebar QListWidget + QStackedWidget
    ├── PageUtils.h            Shared helpers: makeSpinBox, makeResultRow, settings, copy results
    ├── DiagramUtils.h         Collapsible "Geometry" diagram group (#72)
    └── pages/
        ├── PropagationPage.h/.cpp
        ├── AntennaPage.h/.cpp
        ├── LinkPage.h/.cpp
        ├── ReceiverPage.h/.cpp
        ├── JammingPage.h/.cpp
        ├── RadarJammingPage.h/.cpp
        ├── LocationPage.h/.cpp
        ├── RadarPage.h/.cpp
        ├── DetectionPage.h/.cpp
        ├── DopplerPage.h/.cpp
        ├── DigitalPage.h/.cpp
        └── ReferencePage.h/.cpp
```

## Build

From the repo root:

```
bash scripts/build-linux.sh --config Release
```

The script:
1. Builds native libs (`libew`, `ewpresenter`) with CMake.
2. Configures and builds the Qt frontend via `cmake -S frontend/linux`.

Prerequisites:

```
sudo apt-get install build-essential cmake ninja-build qt6-base-dev libgl-dev libopengl0
```

Also install Qt SVG (`libqt6svg6` on Debian/Ubuntu, or equivalent). It is a
separate package that `qt6-base-dev` does not pull in, and the sidebar needs it
at *runtime*: nav icons come from `QIcon::fromTheme`, current GNOME themes
(Adwaita 46+, Yaru) carry most of those names only as SVG, and without the SVG
iconengine `fromTheme` fails silently — the icons are simply absent, with no
error. On a minimal aqtinstall setup it is the separate `qtsvg` *archive*
(`--archives qtsvg`), not a `-m` module. The compiler floor is GCC ≥ 12 or
Clang ≥ 14, with CMake ≥ 3.25.

For a local dev build:

```
bash scripts/build-linux.sh --config Debug
build/linux-frontend/ewcalc
```

AppImage packaging (CI only, requires `linuxdeploy`):

```
bash scripts/build-linux.sh --config Release --package appimage
```

## Key design decisions

### Direct C++ presenter access

The Linux frontend holds `ewpresenter` presenter instances directly as
class members — no interop layer, no bridge. Each page constructs its
presenter, calls `set_on_change()` with a lambda that updates result
`QLabel`s, and wires `QDoubleSpinBox::valueChanged` to the presenter
setters. This is the simplest possible architecture when the UI and
native library share the same process and ABI.

### Qt Widgets over Qt Quick/QML

Qt Widgets gives a native-looking desktop UI with minimal setup. Qt Quick
requires a QML runtime and a significantly larger deployment footprint.
For a calculation-focused desktop tool, Widgets' form-like layout (labels,
spinboxes, result rows) is a natural fit and needs no declarative binding
machinery.

### Navigation: sidebar + stacked widget

`MainWindow` uses a `QListWidget` as a sidebar and a `QStackedWidget` for
the page area. Non-selectable header rows (greyed, smaller font) separate
the Calculators and Reference groups. A `navToStack_` index array maps
sidebar row indices to stack indices, skipping header/spacer rows cleanly.

### Validation state

Validation stays in the presenter layer. The Linux frontend clamps spinbox
values to their declared ranges and renders invalid result sections as dashes
through formatted presenter output. Each input also surfaces its presenter
`FieldError` as a red spinbox outline and a tooltip describing the failure
(`applyFieldError()` in `PageUtils.h`), matching the macOS and Windows
per-field validation UI (#41). Cross-field checks that clamping can't express
— e.g. Location's semi-minor > semi-major constraint, and the Receiver noise
chain's aggregate stage-NF error — are surfaced the same way on the affected
field(s).

## Current state (v1.3.0)

Eleven calculator pages plus the thirteen-page reference library, all
rendered from `ewpresenter::refdata` (`ReferencePage` takes a page index;
`MainWindow` enumerates the pages into the sidebar).

v1.3.0 (radar jamming, #88): new `RadarJammingPage` (self-protection and
stand-off J/S, J/S margin, burnthrough range) with a geometry combo box that
shows or hides the stand-off inputs and swaps the geometry diagram; the
Comms Jamming page gets its own one-way diagram; `&` in group titles is
escaped so it is no longer eaten as a mnemonic.

v1.2.0 (reference library, #73–#87): data-driven `ReferencePage` with
typeset formula images (`formulas.qrc`), per-section QGridLayout formula
columns, section diagrams, and the sidebar enumeration; Quick Values
retired into the domain pages; packaging declares the Qt SVG dependency.

v1.1.0 (coverage & illustration, #69–#72): new `DetectionPage` (required
SNR via Albersheim/Shnidman with Swerling 0–4, fluctuation loss, scan
timing, false-alarm rate) and `DopplerPage` (Doppler shift, PRF ambiguity,
blind speed, range and cross-range resolution); collapsible "Geometry"
diagram groups (`DiagramUtils.h` + `resources/diagrams.qrc`) on six pages;
an SQNR result row on the Receiver page from the core's DR/SQNR split; and
help tooltips filled in on the fields that lacked them.

v1.0.0 (release readiness, #37/#41): every calculator page now surfaces
presenter `FieldError` state as a red spinbox outline and tooltip via the new
`applyFieldError()` helper (see Validation state below), closing the one UX
gap the Windows/macOS per-field validation UI didn't yet cover on Linux.
`AntennaPage`'s gain spinbox lower bound tightened from -10 to -6.35 dBi to
match `AntennaPresenter::set_gain()`'s validation floor. `JammingPage`'s
Rx-gain spin boxes now seed from `presenter_.rx_gain_signal_db()`/
`rx_gain_jammer_db()` instead of hardcoding `0.0`. `AppSettings::instance()`
is now an intentionally-leaked heap singleton rather than a function-local
static, removing a fragile dependency on `atexit()` destruction order
relative to `QApplication`.

No runtime Linux frontend changes in v0.9.0 — that release focused on C bridge
relocation (#22, macOS-only), CI hardening (#23, #25), and Windows MSIX
packaging (#24); see root README.

v0.8.0 (UX parity & accessibility, #18/#19/#20/#21): `setToolTip()` help text
ported from macOS on every input/output across all nine pages (#18);
`setAccessibleName()` added to all `QWidget` inputs, outputs, and buttons
(#19); user inputs persist across sessions via a versioned JSON config at
`$XDG_CONFIG_HOME/ewcalc` (falls back to `~/.config/ewcalc`), with debounced
save-on-change, flush-on-quit, and a "Reset to Defaults" menu action (#20);
each page gains a "Copy Results" button that copies all output fields to the
clipboard via `QClipboard` as `Label: Value` lines (#21). Persistence and
tooltip/accessible-name wiring is centralized in `PageUtils.h` so each page
only supplies a settings group/key and help string per field.

v0.7.0 tightens the Receiver stage NF `QDoubleSpinBox` range to 0–30 dB to
match presenter validation (#9), and updates `DigitalPage` for the renamed
required-SNR-for-Eb/N₀ output (#10).

v0.6.6 documents `makeSpinBox` ownership. No runtime Linux frontend changes in
v0.6.5, v0.6.4, or v0.6.3 — those releases focused on the core library and
presenter layer (see root README).
