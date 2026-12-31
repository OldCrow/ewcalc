# EWCalc — Plan / Status

## Decided [DERIVED]
- Three-layer architecture (libew → ewpresenter → frontend), `bridge` only
  for the macOS Swift frontend.
- Core coding conventions: C++20, strict warnings-as-errors, no external
  deps in libew/ewpresenter, `libew::units` for all RF quantities.
- Core static analysis is clang-tidy (`.clang-tidy`, repo root) + cppcheck,
  matching the existing CI `static-analysis` job — not lizard/CCN, which
  isn't used anywhere in this repo. `scripts/lint-cpp.sh` mirrors CI exactly
  and is a standalone local convenience wrapper (CI's inline commands in
  `ci.yml` are intentionally left as-is, not refactored to call the script).
- cppcheck applies cleanly to the Linux Qt6 frontend with no suppressions
  or Qt-aware ruleset needed — verified against `frontend/linux/src`.
- SwiftLint on the Ventura (macOS 13) machine must come from the official
  GitHub release's portable binary (`portable_swiftlint.zip`), not
  `brew install swiftlint` — Homebrew has no bottle for that OS/formula
  combination and falls back to building the entire Swift toolchain from
  source, which is impractically slow and already failed once (exit 132).
  This is Ventura-specific: on current macOS (e.g. the Tahoe M1 box) the
  formula is bottled and `brew install swiftlint` is fine.
  See `fix-homebrew-source-build` skill and `.swiftlint.yml`/
  `scripts/lint-macos.sh` (added 2026-07-15, closing #43).
- Windows toolchain detection (`scripts/build-windows.ps1`,
  `CMakeLists.txt`'s `EWCALC_BUILD_FRONTEND`) shares one `scripts/
  find-msbuild.ps1` helper: vswhere first, falling back to a
  version-sorted scan of the standard VS install roots. Needed because
  vswhere's cached instance-state reader can lag the actual installer
  version after an in-place VS upgrade (hit on this machine going from
  VS2022 to VS 18 2026) and silently report no installations even though
  VS is fully usable; the fallback is generic across VS version/edition,
  not specific to this machine. See AGENTS.md's Windows toolchain setup.
- Windows C# static analysis (`.editorconfig`, `EnableNETAnalyzers` in
  `ewcalc-winui.csproj`, added 2026-07-16 closing #44) runs only
  `dotnet format style <sln> --no-restore --verify-no-changes` in CI/
  locally — never bare `dotnet format`/`dotnet format whitespace`
  (collapses this codebase's deliberate vertical-alignment style) or
  `dotnet format analyzers` (can't reliably resolve `ewpresenter.net`'s
  C++/CLI types outside a full solution build). Roslyn analyzer
  diagnostics are gated by the normal build instead. See AGENTS.md's
  Windows Frontend conventions.
- **CI and tooling [2026-11-11]** (rules and incidents: CI House Style §1,
  §6, §8).
  - Runner labels float on `*-latest`, except `ubuntu-22.04` for the
    AppImage glibc floor (#111, #112). The macOS job had been pinned to
    `macos-14`, which GitHub retired on 2026-11-02.
  - The canary runs weekly (Saturday 03:55 UTC); a `canary-report` job
    opens a "Canary failed" issue, or comments on the open one (#113).
    Saturday because macOS runners are least contended then; GitHub starts
    scheduled runs hours late.
  - A PR that changes only lint-tool pins builds no front end (`changes` job).
  - Pre-commit (#116): file-hygiene hooks only, enforced by a `precommit`
    CI job on all files. `.gitattributes` sets LF, with CRLF for the
    files Visual Studio and PowerShell own. No `actions/cache` in that
    job (zizmor `cache-poisoning`).
  - **No C++ formatter, by decision.** clang-format was trialled and
    rejected: with a style tuned to the code, about 1,690 of 2,434
    changed lines were lost hand alignment, and still 1,132 of 1,858 with
    the three table files excluded. An untuned style also split one-line
    `if` statements, which detached a cppcheck suppression and cut
    measured coverage from 77.0% to 68.4% (gate 75%). Same reason as the
    `dotnet format` decision above.
  - `reviewdog/action-actionlint` stays at v1.83.0 or newer (#118).
  - **macOS signing secrets in the `release` environment** [2026-12-14,
    #127]. DECIDED (user): deployment refs `main`, `dev/*`, `v*` tags (keeps
    the dev-branch dispatch habit); no required reviewer (sole admin).
    Environment and policies created via the API; `build-macos` takes it
    only on tag/dispatch runs. The five secrets must be re-entered in the
    environment by hand (GitHub never returns values), then the repository
    copies deleted. Until both PRs merge, a dispatch from a branch without
    the wiring still reads the repository copies; after they are deleted,
    only `main`, `dev/*` or a tag can sign.
    DONE 2026-12-15: all five secrets are in the environment only; the
    repository copies are deleted. Dispatch run 357 on main (8f46016)
    signed, notarized (Accepted) and stapled from the environment. #127
    CLOSED (closed early by a "Close #127" in #129's body; a comment
    records the fix).

## GitHub Synchronization [DERIVED]
Last reconciled against live GitHub state: 2026-10-12 UTC (after v1.3.1
and PR #99: no open issues, PRs, or milestones; only branch is main).
- GitHub is the collaborator-facing source for issues and milestones; this
  PLAN.md is the agent-facing durable project state. Keep both in sync.
- When creating, closing, reopening, retitling, or moving a GitHub issue or
  milestone, update this section in the same change set or note why it could
  not be updated.
- Reconcile this section against live GitHub state when either is true:
  (a) the task at hand involves reading the backlog to decide what to work
  on next, or creating/closing/retitling/moving an issue or milestone, or
  (b) more than 7 days have passed since the "Last reconciled" date above.
  Skip the check for tasks that don't touch the backlog or this file at
  all — a per-session or per-task refresh regardless of relevance is
  wasted effort in one direction and a rubber stamp in the other. Update
  the "Last reconciled" date whenever this section is actually re-checked,
  whether or not anything had drifted.
- Dependabot PRs #90–#96 (codeql-action group, actionlint up to 1.79.1)
  merged before v1.3.0; no Dependabot PRs outstanding.

## GitHub Milestones [DERIVED]
Closed milestones are summarized only (title + counts) since their issue
lists are immutable history — fetch details on demand via
`gh issue list --state all --search 'milestone:"<title>"'` if ever needed.
Open milestones are fully itemized here since they reflect actionable state.
- v0.7.0 — Correctness (closed, #1): 0 open / 8 closed.
- v0.8.0 — UX Parity & Accessibility (closed, #2): 0 open / 7 closed.
- v0.9.0 — Infrastructure & Hardening (closed, #3): 0 open / 4 closed.
- v1.0.0 — Release Readiness (closed, #4): 0 open / 4 closed.
  - #26 CLOSED — Add CHANGELOG.md (backfilled from README) and CONTRIBUTING.md.
  - #27 CLOSED — Add Doxyfile and publish API docs (comments are already Doxygen-style).
  - #28 CLOSED — Create user-facing "Formulas & references" document (output ↔ EW101 equation map).
  - #29 CLOSED — Final domain audit: re-verify every formula against EW101/102/103 with citations recorded in tests.
  - Milestone closed on GitHub 2026-07-14; no further v1.0.0 work planned.
- v1.1.0 — Coverage & Illustration (closed 2026-09-06 UTC, #5), created
  2026-09-05. Released as tag v1.1.0.
  - #62 CLOSED 2026-09-06 — resolved as already-implemented: the
    converter-based colour-coding (`FieldErrorToBrushConverter` on
    `BorderBrush`) shipped in v0.8.0 on every input of all pages; verified
    at runtime on the Windows machine (clean startup, red border + dashed
    sub-section on an invalid Location EEP input). The issue's premise
    ("ships without colour-coding") was stale — the crashing
    dependency-property attempt had already been superseded by the
    classic-binding approach the issue itself proposed as option 2.
  - #66 CLOSED 2026-09-05 — ewcalc_frontend target wired on macOS
    (ad-hoc signing; scripts/build-macos.sh stays the signed path);
    stale Phase-N naming purged repo-wide.
  - #67 CLOSED 2026-09-05 — header/formulas.md were already correct;
    stale DISCREPANCY note retired from test_radar.cpp.
  - #68 DONE 2026-09-06 — citation sweep completed against the physical
    books under the precedence rule; all seven headers now carry source
    attribution. Yield: firm pins (ERP, sensitivity, Fresnel, bulge,
    jamming set, digital set), five fidelity-docket deltas (DR 1.76 dB,
    beamwidth 30000/29000, horizon 4.122/4.11, both location CEP
    formulations), several verified-absent anchors (dBi/dBd, Friis
    closed form, SFDR, noise temp, coherent integration, dwell/FAR,
    all five Doppler/Resolution formulas — Adamy teaches those by
    nomograph/context), and the convention that Adamy never numbers
    equations. Wegner R-722-PR itself was then obtained from rand.org
    and checked: all three location primaries resolved, zero [OPEN]
    markers remain repo-wide. Fidelity docket subsequently cleared —
    see Provenance Framing.
  - #69 CLOSED 2026-09-06 — Radar detection statistics calculator on all
    three frontends (Albersheim + Shnidman with Swerling 0–4, fluctuation
    loss, dwell/hits/FAR; Shnidman constants validated against the
    exact-theory oracle in scripts/detection_oracle.py, worst error
    0.30 dB — the oracle needs scipy, not part of the test suite;
    reference values are baked into test_radar.cpp). WinUI3 pane shipped
    and runtime-verified (outputs match the presenter defaults).
  - #70/#71 CLOSED 2026-09-06 — one "Doppler & Resolution" pane
    (DopplerPresenter): Doppler shift, unambiguous range/velocity, first
    blind speed (dilemma product R_u·v_u = c·λ/8 test-guarded), range and
    az/el cross-range resolution. All three frontends; WinUI3 pane
    runtime-verified.
  - #72 CLOSED 2026-09-06 — Static geometry diagrams: ten SVG masters +
    PNG pipeline (7126d8c); style ratified by user. Wired into six panes
    on all three platforms — macOS/Linux (32f7d83), WinUI3 as collapsed
    Expander sections with the PNGs MSBuild-linked from the shared
    assets/diagrams/png set (not duplicated). Tier-3 panes deliberately
    have no diagram (Link/Radar/Digital/Detection are log-domain
    arithmetic; a Pd/SNR curve family would cross into the fenced-off
    plotting scope).
  - Reference material: R&S "Radar and electronic warfare" eGuide
    (Christian Wolff) used 2026-09-05 as the coverage checklist for #69–#72.
- v1.2.0 — Reference Library (open, #6), created 2026-09-06. Vision: a
  reference page per calculator where it makes sense — formulas in
  standard AND log form side by side (one equation per row), curated
  tables, thumbnails in the #72 style. Content compiled clean-room from
  multiple public sources under the citation precedence rule, never
  transcribed from the R&S eGuide that inspired it.
  - #73 IMPLEMENTED on dev/v1.2.0 (2026-09-09), awaiting cross-platform
    verification before close. Data layer: ewpresenter::refdata
    (pages → sections → rows; Value and Formula row kinds) + ewp_ref_*
    bridge accessors + test_reference; all three Reference pages now
    render from it (per-frontend content tables deleted). RESOLVED
    design point: formulas render as typeset SVG snippets
    (assets/formulas/, render-diagrams.sh renders 2x PNGs, mid-gray
    for both themes) with Unicode plain-text equivalents from the data
    layer as accessibility label, tooltip, and copy text — chosen by
    the user over monospace text; all masters share font-size 15 and
    frontends display at exact 1x so glyph size matches across
    formulas. Proof row: FSPL standard (4πdf/c)² | log 32.44 form.
    MSVC gets /utf-8 on the UTF-8-literal TUs. VERIFIED macOS (build,
    14/14 ctest, SwiftLint, visual). VERIFIED Windows 2026-09-09: MSVC
    Release core build warning-free, 14/14 ctest (incl. new
    test_reference/test_bridge), full WinUI solution build warning-free,
    `dotnet format style --verify-no-changes` clean, and a runtime check
    of the packaged app — Reference page renders from refdata, both FSPL
    formula images display, all four spot-checked calculator pages still
    compute (no regression from the PageCodeBehinds.cs trim). The four
    WinUI inspection caveats from commit 6be6f6a's PR-side report are
    now all resolved:
      - UTF-8 across the CLI boundary: CORRECT. ToManaged(const char*)
        routes through the existing UTF-8 decoder and maps nullptr to
        managed null (preserving refdata's "field absent" convention).
        Verified live: ≈, π, ², ₁₀ all render and survive to the
        clipboard intact.
      - ImageOpened sizing: CORRECT and DPI-safe. Width is in DIPs, so
        PixelWidth/2 on a 2x master keeps the formula matched to
        surrounding text at any display scale.
      - C4679 pragma: still needed. It fires under VS 17.x, which CI
        used on windows-2022; confirmed VS 18 2026 (MSVC 19.51) no longer
        emits it. Comment in RefData.cpp now says to drop the pragma
        once the windows-latest image ships VS 18 (the job floats on
        windows-latest since 2026-11-11).
      - Formula-row spacing: acceptable for the single proof row, but
        see the alignment item under Known Gaps before #74-#78 add
        multi-row formula sections.
    Two defects found and FIXED on this branch by running the app:
      - Formula copy text was WinUI-only-divergent — it copied just the
        standard form while macOS and Linux both copy
        `std   |   log`. Now matches verbatim.
      - Two CA1859 warnings (FrameworkElement return types) had broken
        the repo's warning-free-build standard; concrete Grid/StackPanel
        return types restored it.
    PENDING: Linux VM compile+visual (new formulas.qrc).
  - #74 OPEN — Propagation reference page (+ dB math unless split out).
  - #75 OPEN — Antenna types reference page (isotropic model, per-type
    specs, pattern thumbnails; band-letters table here or split).
  - #76 OPEN — Link budget reference page (canonical diagram + equation
    columns).
  - #77 OPEN — RCS reference page (simple-shape formulas + typical-
    target table, m² and dBsm).
  - #78 OPEN — Umbrella for remaining per-calculator reference pages;
    split as designs firm up.
  - #79 IMPLEMENTED on dev/v1.2.0 (2026-09-10, filed and built same
    day at user request, before #77): Glossary reference page — seven
    sections of one-line definitions incl. the ERP-vs-EIRP convention
    record (Adamy's EW usage: "ERP" with dBi gains, strictly EIRP,
    2.15 dB offset documented). Pure data-layer page, no assets.
  - PROGRESS 2026-09-10: #74 (Propagation + dB & Units pages, split per
    user), #75 (Antenna Types + Frequency Bands pages; antenna-diagram
    review round applied), #76 (Link Budget page + waterfall diagram)
    all IMPLEMENTED on dev/v1.2.0 and green through manual-dispatch CI;
    awaiting the user's batched cross-machine UI pass. Reference nav is
    data-driven on all three frontends (a new refdata page = one icon-
    map entry per platform). Later same day: #77 IMPLEMENTED (RCS page —
    scattering-regimes diagram, six optical-region shape maxima,
    insect→ship target table in m² and dBsm with dBsm copy values) and
    #79 IMPLEMENTED (see its entry). All verified in the user's Linux
    and Windows UI passes (fixes at 7fadf97/24693cc/0250405).
  - DECIDED 2026-09-10 — page order: Quick Values first (provisional),
    then general references (Glossary, dB & Units, Frequency Bands),
    then pages in calculator order (Propagation, Antenna Types, Link
    Budget, RCS, ...). New pages insert by calculator position.
  - DECIDED 2026-09-10 — Quick Values rule: QV stays a deliberately
    small "most-reached-for" front page; duplication with domain pages
    is free (shared static row arrays), so per table: when a domain
    page ships the richer version, QV drops the table (RCS did this at
    #77) or keeps a trimmed high-frequency subset. Still on QV:
    Antenna Gain + Sidelobes (quick-entry density), Noise Floor
    (cross-domain), Eb/N₀ (until a Digital page exists). Re-evaluate
    QV's residence at milestone close.
  - #78 CLOSED 2026-09-12: split (user-ratified: combined Radar &
    Detection page; all domains in v1.2.0) into #82 Receiver, #83
    Jamming, #84 Location, #85 Radar & Detection, #86 Doppler &
    Resolution, #87 Digital/DSSS — ALL IMPLEMENTED on dev/v1.2.0 the
    same day (through 7f2223d). Fourteen reference pages total; every
    calculator pane has its page. Highlights: #83 restructured after
    user review (the #72 diagrams depict RADAR jamming — radar SPJ/SOJ
    J/S forms added with the 71 dB constant and the R⁴-vs-R² note;
    comms J/S its own section; jamming calculator relabeled "Comms
    Jamming", #88/v1.3.0 filed for the radar calculator); #84 shows
    both Wegner EEP→CEP forms; #85 fixed a doc typo (radar.h +
    formulas.md said 20·log₁₀(R)=(…)/4; the implementation was always
    40·log₁₀ — prose corrected, code untouched); #86 carries the
    dilemma product; #87 completed the QV shrink (RCS and Eb/N₀ tables
    superseded by domain pages; QV = 3 cross-domain sections).
    PINNED 2026-10-11 (user, from the book): J/S is the topic of
    EW101 Sec 9.2, J/S ratio at Sec 9.2.3. Burnthrough: stand-off at
    Sec 9.3.4 (its formula carries the constant as −71), self-
    protection at Sec 9.3.5. No radar-jamming pins remain open.
  - ONCE-OVER + QV RETIREMENT 2026-09-12 (macOS session, 816e94c +
    1e983c1): RCS moved before Radar & Detection; glossary EEP entry
    now quotes Wegner Eq 24a; log-periodic band range normalized to
    IEEE letters. Quick Values RETIRED and redistributed (Yagi gain
    ladder + whip typicals → Antenna Types; Sidelobe Levels → its own
    Antenna Types section; Noise Floor ladder → Receiver). Sidebar
    opens at Glossary; thirteen pages, all domain-organized.
  - GATE (user, 2026-09-12): NO milestone PR until the user completes
    Linux and Windows UI passes over #82–#87. #82–#87 stay open on
    GitHub for the PR to close. BOTH PASSES ARE NOW DONE — Linux
    (close-out below) and Windows (2026-09-12, below) — so the gate is
    satisfied for #82–#87; what remains before the PR is the macOS and
    Linux half of the formula-column restructure (Known Gaps).
  - WINDOWS UI PASS 2026-09-12 (#82–#87 on dev/v1.2.0 at c4882db): core
    14/14, WinUI solution warning-free, dotnet format clean. All 13
    reference pages driven via UIA — 93/93 formula and diagram images
    load, every page reviewed visually, all 67 formula PNGs and 23
    diagrams staged into the package. Calculator outputs unchanged and
    the "Comms Jamming" relabel is live; formula copy still yields
    `std   |   log`. Spot-checked content renders right: #85's
    40·log₁₀ range form, the kT and Eb/N₀ notation, 1d44219's subscript
    glyphs.
    ONE defect found and fixed — the WinUI formula-pair wrap gap, now
    CLOSED. 1e983c1 gave WinUI MaxWidth + Stretch=Uniform intending
    shrink-to-fit, but the pair sits in a horizontal StackPanel, which
    measures children with unbounded width: MaxWidth caps upscale and
    never shrinks, so at the 860 px default the radar-range log form
    clipped mid-equation at the card edge. Wrapping the pair in a
    Viewbox (Uniform, StretchDirection=DownOnly) gives it a finite width
    and scales it down; natural size stays the ceiling. Verified clean on
    all 13 pages at 860 px and again at 700 px: no horizontal scrollbar,
    no image past the viewport edge. (The one Viewbox around the pair was
    superseded later the same day by one per form — see the column fix
    below — once the forms became column-bound.)
    THEN, at the user's direction, the flow-layout column alignment
    (Known Gaps) was closed on WinUI too: one Grid per section, standard
    forms in a shared Auto column and log forms in the star column, so
    every log form in a section shares a left edge. Propagation's six
    distinct log-form left edges collapsed to one per section; all 13
    pages re-verified clean at 860 px and 700 px, copy buttons intact on
    both row kinds. Accepted trade-off: a log form that must shrink no
    longer matches its standard form's glyph size — unavoidable once the
    two are column-bound, and only visible below ~900 px. macOS and Linux
    keep the flow layout until a session on those machines can verify the
    same restructure.
  - WINDOWS UI PASS 2026-09-10 (#74-#77, #79 on dev/v1.2.0 at 7fadf97):
    core 14/14, WinUI solution warning-free, dotnet format clean; all 8
    reference pages driven via UIA with every formula/diagram image
    verified loaded (46/46) and each page reviewed visually; calculator
    outputs unchanged. Four WinUI defects found and fixed:
      - Section headers: the WinUI-only uppercase mangled notation
        ("RATIO → DB", "ABSOLUTE DB UNITS", "(KT, 290 K)"). Replaced the
        one-off Eb/N₀ patch with a token list (dB family, Hz family, kT,
        Eb/N₀) restored at source positions — extend it when a title
        gains new notation.
      - Value rows at the 860 px default window: Glossary prose sized the
        Auto value column to its unwrapped width, crushing labels to
        nothing and clipping values and copy buttons. Label column Auto
        (capped 280), value column star + word-wrap — the Linux 7fadf97
        and macOS behaviour.
      - Nav grouping (user-reported): PROPAGATION / ANALYSIS / REFERENCE
        headers replaced by the "Calculators" / "Reference" pair macOS
        and Linux use.
      - Compact-mode group boundary (user-reported): the stock separator
        brush is near-invisible on the dark pane, and the reference items
        reuse calculator icons, so collapsed they read as repeats. The
        Reference separator now overrides NavigationViewItemSeparator-
        Foreground on that element only (the key also draws the pane
        border), with literal per-theme ControlStrongStroke colours — a
        StaticResource alias from the element-local theme dictionary
        resolved to nothing and hid the line entirely.
    Not fixed, noted: formula pairs don't wrap on WinUI — the widest
    (knife-edge) fits the 860 px default with ~60 px to spare but would
    clip in a narrower window (Linux solved its equivalent with
    WrapLongRows). The flow-layout column alignment (Known Gaps) is now
    visibly ragged on Propagation.

- v1.3.0 — Calculator Growth (closed, #7): 0 open / 1 closed.
  - #88 CLOSED — Radar jamming calculator (SPJ/SOJ): separate sidebar
    tab (ratified); the comms-only calculator was relabeled "Comms
    Jamming" on dev/v1.2.0 the same day. Radar J/S forms + 71 dB
    constant need physical-book pins (also owed on their v1.2.0
    reference-page copies).
    IN PROGRESS 2026-10-11 on dev/v1.3.0 (milestone branch, same
    one-PR model as v1.2.0). Core DONE: libew self_protection_js /
    stand_off_js + burnthrough inversions, RadarJammingPresenter
    (int geometry 0 = SPJ / 1 = SOJ; SOJ-only fields never block an
    SPJ result), ewp_radar_jamming_* bridge, tests 14/14.
    DECIDED: one pane with a geometry picker (each mode maps to its
    existing #72 diagram); no frequency input (it cancels); constant
    kept exact at 70.99 (Adamy rounds to 71, same precedent as 4.122).
    Frontend panes DONE on all three. Verified here: macOS app builds
    warning-free + SwiftLint clean; the Qt6 frontend also builds on
    this Mac (Qt 6.11.2 present) under -Werror + lint-linux.sh clean;
    WinUI uncompiled. NOT yet seen on screen on any platform — each
    needs a UI pass (macOS here, Linux VM, Windows box).
    DECIDED (user, 2026-10-11): diagrams aligned to their calculators —
    the two radar diagrams now live only on Radar Jamming; Comms Jamming
    got a new one-way geometry diagram (jamming-comms), also on the
    reference page's Comms Jamming section.
    Selector note: geometry is a segmented picker (macOS) / combo box
    (Linux, WinUI) — no prior pane had an int-enum selector.
    VERIFIED macOS 2026-10-11 (clean Release build, app driven via AX
    scripting + screencapture): both modes compute the presenter-test
    values, stand-off rows hide in SPJ mode, Geometry diagram swaps with
    the mode, Comms Jamming shows only jamming-comms. Fixed from the pass:
    stale "Jamming" pane title (macOS + WinUI; WinUI home card split into
    Comms/Radar Jamming), stand-off diagram R_T/R_J subscripts (U+2C7C has
    no glyph in the render font) and both radar diagrams' jamming labels
    clipping their lines.
    CI: dispatch runs on dev/v1.3.0 all green after the Linux Qt 6.2 fix
    (eb7e600). A notary 403 "agreement missing or expired" right after
    accepting Apple's agreement is propagation lag — it cleared on its own.
    VERIFIED Linux 2026-10-11 (Ubuntu 26.04 VM, Qt 6.8.3): all seven
    checks pass. The out-of-range check can't fire on Linux by design —
    an audit found all 82 spin boxes clamped to (81) or inside (1) their
    presenter bounds, so no invalid value can be entered. Fixed from the
    pass: '&' mnemonic eating group titles ("Radar & jammer", "Doppler &
    ambiguity", 7b4ddae); stand-off J/S formula squeezed to half size by
    the 300 px std-form cap (now applied only beside a log form);
    selected sidebar icon washed out by the style's highlight tint; stale
    "see the Jamming calculator" reference text.
    Partial-band fix (same pass, core — reaches all frontends):
    BW_opt now spends only the margin over the J/S threshold
    (10^((J/S − J/S_req)/10); identical at the 0 dB default), and below
    threshold reports "J/S below threshold" / "N/A" instead of a
    sub-channel bandwidth shown as 0.000. Threshold term is our
    generalisation of Adamy's 0 dB per-channel target. BOOK-CHECKED
    2026-10-11 (user): EW102 Sec 5.9.1.2 gives the rule, not a formula —
    J/S = 0 dB per channel is the goal, so total J/S fixes the channel
    count (20 dB → 100 channels). BW_opt is that rule in closed form.
    CI: dispatch run 38192845739 on 8b8031e all green (all three
    frontends, sanitizers, static analysis, coverage, docs).
    REMAINING for #88:
    - macOS re-check DONE 2026-10-11: pbopt-std.png re-rendered (only
      that PNG changed — renders are deterministic); defaults 58.000 MHz
      / 100.000 %, 5000 km → J/S −43.5 dB, "J/S below threshold" / "N/A";
      Margin M and Rationale text correct. The stand-off J/S squeeze
      reproduced on macOS too (400 pt column cap on a lone std form, ~2/3
      size) — fixed the Linux way: the cap and the shared column width
      now apply only to std forms with a log form beside them; paired
      sections (Propagation) still align.
    - Windows UI pass DONE 2026-10-11 (Zen box, dev/v1.3.0 at f7e636f):
      core 14/14 warning-free; first WinUI compile of the pane builds
      clean (only the known local NETSDK1198, see Known Gaps); dotnet
      format style clean. Driven via UIA + screen capture. No defects.
      Passed: nav order + shield icon; SPJ hides the three stand-off
      inputs, 17.0 dB / 2.821 km / "Jammer effective"; SOJ shows them,
      −20.9 dB / 66.786 km / "Radar burns through"; diagram swaps with
      the mode, R_T/R_J and Gₘ/Gₛ subscripts clean; mode + inputs survive
      a restart; Comms Jamming pane and reference section show only
      jamming-comms; 5000 km → "J/S below threshold" / "N/A"; reference
      stand-off formula at full size (723 px physical ≈ 578 logical at
      125 %), Margin M / Rationale text present.
      Out-of-range check UNREACHABLE by design, as on Linux — the
      premise that WinUI accepts free text was wrong: every NumberBox
      carries Minimum/Maximum equal to the presenter bounds (RCS 100
      clamps to 60), and an emptied field (NaN) is ignored app-wide, so
      results keep the last valid value.
    - RELEASED 2026-10-11 (local; 2026-10-12 UTC): v1.3.0 published —
      https://github.com/OldCrow/ewcalc/releases/tag/v1.3.0 — all four
      artifacts (.dmg, .msix 1.3.0.0, .AppImage, ewcalc_1.3.0_amd64.deb);
      .msix provenance attestation verified; tag CI green. Path: PR #97
      squash-merged (3a599bd); release commit 0294ad3 (four-place bumps,
      macOS bundle 1.3.0/5; CHANGELOG dated with release links added for
      v1.1.0–v1.3.0; READMEs updated for the eleventh calculator); main
      CI green on 0294ad3 before tagging; signed tag v1.3.0; draft
      published with generated notes, as v1.2.0 was.
    - VERSION DEFECTS FOUND post-release 2026-10-12 (artifact check on the
      published v1.3.0 DMG and AppImage): the DMG's app had NO
      CFBundleShortVersionString/CFBundleVersion — app/Info.plist reads
      $(MARKETING_VERSION)/$(CURRENT_PROJECT_VERSION), which CMake never
      set (it set MACOSX_BUNDLE_*, which only fills ${...} placeholders),
      so Xcode dropped both keys; the AppImage binary reported 1.1.0 from a
      hard-coded main.cpp literal (the fifth version location the checklist
      had missed). Signing/notarization were fine. Fixed in v1.3.1 (below).
    - v1.3.1 (patch, branch release/v1.3.1): root CMakeLists.txt is the
      single version source for CMake-built artifacts via
      cmake/EwcalcVersion.cmake (macOS + Linux frontends); macOS sets the
      two Xcode settings; Linux passes EWCALC_VERSION to main.cpp;
      CFBundleVersion = release version (no separate build number — no
      shipped build ever carried one). scripts/check-version.sh checks the
      appxmanifest and the built .app; CI runs it after the macOS build.
    - RELEASED 2026-10-12 UTC: v1.3.1 published (Latest) —
      https://github.com/OldCrow/ewcalc/releases/tag/v1.3.1 — PR #98
      squash-merged (0f590a5); main CI green; signed tag v1.3.1; tag CI
      green; draft published with generated notes. Verified from the
      published draft before publishing: DMG app CFBundleShortVersionString
      and CFBundleVersion = 1.3.1 (check-version.sh passes), universal,
      Developer ID + notarized, DMG stapled; AppImage binary reports 1.3.1.
      VERIFIED on the Zen 2026-10-11 from the published assets: .deb
      control Version 1.3.1, binary carries exactly one version string,
      "1.3.1" (UTF-16, from EWCALC_VERSION; no stale 1.1.0/1.2.0/1.3.0),
      CPack version from PROJECT_VERSION, so the whole chain reads the
      root version; .msix Identity 1.3.1.0 x64. Both attestations verify.
    - WinUI assembly version FIXED, MERGED 2026-10-12 (PR #99, 4fab90e;
      main CI green): the v1.3.1 check found ewcalc-winui.exe/.dll at the
      .NET SDK default FileVersion 1.0.0.0 (the csproj set no <Version>;
      the package version in Windows Settings was always correct). The
      csproj now reads the root CMakeLists.txt version with an MSBuild
      property function (Version, AssemblyVersion, FileVersion X.Y.Z.0)
      and errors if the line is missing; the Windows CI "Check app
      version" step fails if the built exe disagrees (passed on #99:
      1.3.1.0). DECIDED (user): no release for this alone — it ships
      with the next one, under CHANGELOG [Unreleased].
      Version locations now: root CMakeLists.txt (source for macOS,
      Linux, and WinUI assemblies) + Package.appxmanifest (by hand,
      checked by check-version.sh). Release checklist: bump those two
      and the CHANGELOG.
      Branches: release/v1.3.1, dev/v1.3.0 and fix/winui-assembly-version
      are all deleted, on the remote and locally; main is the only branch.

## Next Steps [OPEN]
- **v1.3.2 security-hardening patch** [2026-12-14], MERGED as #128
  (c3c6710; main CI run 353 green on all three frontends); #127's
  environment wiring merged as #129 (b6dc4af). Dispatch run 355 on main
  (af0e03b) all green 2026-12-14: pinned linuxdeploy digests matched,
  DMG signed + notarized via the `release` environment, MSIX/AppImage/.deb
  packaged and attested — closes the floated-runner packaging gap.
  RELEASED 2026-12-15 UTC (2026-12-14 local): v1.3.2 published (Latest) —
  https://github.com/OldCrow/ewcalc/releases/tag/v1.3.2 — signed tag on
  b21a634, tag CI run 356 green, all four assets, generated notes.
  VERIFIED on the Zen from the published assets: .deb control Version
  1.3.2, binary carries exactly one version string, "1.3.2" (UTF-16; no
  stale 1.1.0-1.3.1); .msix Identity 1.3.2.0 x64; ewcalc-winui.exe
  FileVersion 1.3.2.0 (first release with #99's fix). Both attestations
  verify. DMG and AppImage VERIFIED 2026-12-15 (cloud, Linux) with the
  extended scripts/check-version.sh on the downloaded assets (sha256
  match the release digests): app CFBundleShortVersionString and
  CFBundleVersion 1.3.2, universal; AppImage binary carries exactly one
  version string, "1.3.2". The extended script fails on the v1.3.0 assets
  exactly as the 2026-10-12 defects predict (both plist keys absent;
  AppImage "1.1.0"). v1.3.2 tag also built and tested clean on Linux GCC
  13 (core + tests, 14/14). Source: the
  2026-12-14 security review (7 findings: 5 low, 2 informational) plus a
  follow-up sweep. DECIDED: fix findings 1–6 now, file 7 as #127 (needs a
  repo-settings change: a protected `release` environment for the macOS
  signing secrets). Fixes: receiver stages bounded in the presenter (NF
  0–30, gain −60–60, max 32 = `EWP_RECEIVER_MAX_STAGES`), formatter
  switches to `%e` at |v| ≥ 1e12 (the sweep found 32 worst-case stages
  print a 63-digit noise temperature with no unit), WinUI NaN stage filter
  + save catches, macOS `Int32(clamping:)`, Linux `QSaveFile` + 1 MiB
  config cap, linuxdeploy SHA-256 pins, pre-commit rev frozen to a SHA.
  Version 1.3.2 in CMakeLists.txt + appxmanifest; CHANGELOG dated
  2026-12-14 (re-date at tag time if later).
  VERIFIED on Windows: core Release 14/14 with new tests (shown to fail on
  the old presenter), WinUI build clean, `dotnet format style` clean, an
  extreme-input sweep of all 11 presenters (~5M combos) finds 0 valid
  outputs with inf/nan/truncated strings. UIA run: clearing a stage box
  no longer crashes and 40 adds persist 32 stages. NOT verified: the old
  build's crash (finding 2) was not reproduced at runtime; macOS and Linux
  changes compile only in CI (they passed there).
  BEFORE TAGGING: run `ci.yml` by `workflow_dispatch` from `main` — it
  also signs from the new `release` environment for the first time, and
  exercises the pinned linuxdeploy step (tag/dispatch only) and the
  floated-runner packaging gap in Known Gaps. If upstream rebuilt
  `continuous` since 2026-12-14 the digest check fails by design: review,
  then update the digests.
- After v1.3.2, no milestone is open; pick the next scope (more
  calculators under "Calculator Growth") when work resumes.
- The PENDING PINS carried from v1.2.0 (radar SPJ/SOJ forms + the 71
  constant, including the reference-page copies) are RESOLVED: #88 pinned
  them to EW101 Sec 9.2.3 / 9.3.4 / 9.3.5 in jamming.h, constants.h,
  reference_data.cpp and docs/formulas.md. The full formula-fidelity
  sweep remains future assurance work (see Provenance Framing below).

## GitHub Issues Without Milestone [DERIVED]
Same leaner convention as milestones above: closed items are a count only
(fetch via `gh issue list --state closed --json number,title,milestone -q
'.[] | select(.milestone == null)'` if ever needed); open items are fully
itemized since they're actionable.
- Open issues without milestone: 0 as of 2026-08-22.
- Closed issues without milestone: 9 (#5, #6, #37, #38, #39, #41, #43, #44,
  #45) as of 2026-08-22.
  - #43 CLOSED 2026-07-15 — SwiftLint set up as a standalone script
    (`scripts/lint-macos.sh`, matching the `lint-cpp.sh`/`lint-linux.sh`
    pattern) with a baseline `.swiftlint.yml`; codebase runs `--strict`
    clean.
  - #44 CLOSED 2026-07-16 — Roslyn analyzers / `dotnet format` set up for
    the Windows frontend, verified on an actual Windows/MSBuild toolchain
    (VS 18 2026); baseline CA1805/CA1001 findings fixed; CI step added.
    See Decided above for the exact `dotnet format` scoping.
  - #45 CLOSED 2026-07-15 — All four cppcheck baseline findings fixed;
    `scripts/lint-linux.sh` gated with `--error-exitcode=1`.

## Session Close-out 2026-09-05/06 (Windows) [DERIVED]
- v1.1.0 is COMPLETE and tagged. The Windows session delivered: WinUI3
  Detection and Doppler & Resolution panes (DetectionAdapter /
  DopplerAdapter in ewpresenter.net + XAML pages + settings
  persistence), the Receiver SQNR result row, #72 Geometry Expander
  sections on all six panes, and #62 closed as already-implemented
  (see milestone notes). Verified on the Windows machine: MSVC core
  build with all 13 tests passing, solution build warning-free,
  `dotnet format style --verify-no-changes` clean, and a runtime smoke
  of the packaged app (outputs cross-checked: SQNR−DR = 1.76 dB,
  Doppler 20.01 kHz @ 10 GHz/300 m/s, diagrams render, red-border
  validation live).
- Windows dev-run quirk recorded in AGENTS.md: the raw exe cannot run
  unpackaged (no WindowsPackageType=None) — register the loose AppX
  layout instead. The stale packaged v1.0.2 install was removed from
  this machine in the process; installing the v1.1.0 release MSIX
  restores it.
- RELEASED 2026-09-06: after the user's review, a UX parity round landed
  before tagging — help tooltips on every input/result across all panes
  on all three platforms (WinUI first, then ported to macOS/Linux),
  Propagation regime InfoBar → result row, Location "About CEP" InfoBar →
  per-row tooltips, nav pane widened, and the error-bound tooltips'
  blank-square fix (converter falls back to help text via
  ConverterParameter). The user visually verified all three platform UIs.
  An initial v1.1.0 tag (pre-fixes) was deleted via a temporary
  "Protect release tags" ruleset adjustment by the user; the final tag
  sits on the docs commit with README/frontend-README coverage of the
  new panes. Tag CI fully green; Release published with all four
  artifacts (signed+notarized .dmg, .msix, .AppImage, .deb).
- #73 VERIFIED all three platforms 2026-09-09/10: Linux VM and Windows
  passes done by the user (their fixes pulled: Linux sidebar-icon/
  AppImage-plugin/monospace-font round, WinUI copy-text parity), then a
  manual-dispatch CI run on dev/v1.2.0 went fully green at 640457c —
  including the AppImage deploy, after adding libqt6svg6 +
  qt6-gtk-platformtheme to the Linux job's apt line (cc933f6 updated
  AGENTS.md prerequisites but not CI). Ready to close with the PR.
- Branch/PR model for v1.2.0 (user-ratified 2026-09-10): ONE PR for the
  whole milestone — the arc builds naturally off #73, and each PR costs
  a cross-machine UI verification round, so splitting inflates work.
  All issues land on dev/v1.2.0 (subagent worktree branches merge
  there); validate at sensible checkpoints with manual CI dispatch
  (`gh workflow run ci.yml --ref dev/v1.2.0` — CI does not trigger on
  dev pushes; dispatch also exercises tag-gated-otherwise packaging)
  plus Windows/Linux UI passes; the final PR should be a slam dunk.
- RELEASED 2026-09-13: v1.2.0 published —
  https://github.com/OldCrow/ewcalc/releases/tag/v1.2.0 — with all
  four artifacts (signed+notarized .dmg, .msix, .AppImage,
  ewcalc_1.2.0_amd64.deb) and provenance attestations; tag CI fully
  green. Path there: PR #89 squash-merged by the user (4c1fc19) after
  the "Protect main" ruleset was found requiring stale pre-#66
  "— Phase N" check contexts (fixed to the real job names — first PR
  ever surfaced it); Dependabot #80/#81 merged; milestone #6 closed
  (twelve issues). The first v1.2.0 tag (1acf234) was deleted and
  re-cut on e60c42b: frontend/linux/CMakeLists.txt carries its OWN
  project VERSION (its comment says so) and had stamped the .deb as
  1.1.0 — a dpkg-upgrade breaker, caught on the draft before publish.
  RELEASE CHECKLIST (since v1.3.1): bump the version in TWO places —
  root CMakeLists.txt project VERSION and Package.appxmanifest
  (X.Y.Z.0) — plus the CHANGELOG. macOS and Linux derive theirs from the
  root (cmake/EwcalcVersion.cmake); scripts/check-version.sh verifies the
  manifest and, given a built .app, the bundle. After release, still
  check the published DMG/AppImage/.deb/.msix versions.
  (History: v1.2.0 found the Linux CMake copy, v1.3.0 the macOS plist and
  the main.cpp literal — three drifted copies, now gone.) The user disabled
  "Protect release tags" for the re-cut — CONFIRMED re-enabled 2026-10-11.
  Carried: radar J/S pinned (EW101 Sec 9.2.3, 9.3.4 SOJ, 9.3.5 SPJ;
  see #83 entry); v1.3.0 #88 radar jamming
  calculator; full formula-fidelity
  sweep as future assurance work.

## Session Close-out 2026-09-12 (Linux UI pass) [DERIVED]

Final Linux pass over the thirteen-page reference library. Every reference
page walked at both the 1180 px default and the 980 px window minimum; build
clean under `-Werror`, 14/14 tests.

Fixed this session (all pushed to `dev/v1.2.0`):
- `ac7b433` — formula images now shrink to fit, completing the 1e983c1
  sizing audit. The audit gave macOS `maxWidth + scaledToFit` and WinUI
  `MaxWidth + Stretch="Uniform"`, both genuinely responsive, but Qt got a
  fixed 560-logical cap, which is a different thing: a QLabel pixmap is a
  fixed size, so the widest masters still set the page's minimum width and a
  static cap only moves the overflow threshold. At 980 px Radar & Detection
  clipped its text behind a horizontal scrollbar with the copy buttons off
  the right edge. Replaced with a `FormulaImage` QLabel that rescales to the
  width it is given (aspect-preserving, never past natural size,
  `heightForWidth` + small `minimumSizeHint`). Linux now matches the other
  two rather than being the one frontend that cannot adapt.
- `1d44219` — proper subscript glyphs in the reference prose (shared
  refdata, so macOS and WinUI inherit it with no code change). See the
  entry below for what the Windows pass should look at.
- `.deb`/`.rpm` Qt SVG dependency — see the resolved Known Gaps entry.

Carried into the Windows session:
- **Font coverage for the new glyphs.** `Rⱼ` is U+2C7C (Latin Extended-C),
  rarer than the rest; `Gₛ Gₘ Rₜ Rₘₐₓ` are U+2090 block. All render in
  Yaru's UI and monospace fonts — unverified in Segoe UI / Consolas, where
  a gap shows as tofu. Affected rows: Jamming (`Gₛ vs Gₘ`, `Ranges`),
  Location (`Geometry`), Doppler & Resolution (`Adamy's form`,
  `Resolution cell`), Digital / DSSS (`BW vs R(bit)`), RCS
  (`Range scaling`, now `⁴√σ`).
- **Narrow-window check on Radar & Detection**, the page that broke here.
  WinUI's `MaxWidth`/`Uniform` should shrink correctly, but it is the one
  worth resizing by hand.
- **Uppercase-subscript caveat.** The typeset masters render G_S/G_M/R_T/R_J
  with uppercase subscripts; the prose now shows lowercase glyphs, because
  Unicode has no uppercase subscripts (nor b/z/θ — those three cases took
  the parenthetical form `σ(θ)`, `θ(az)`, `θ(el)`, `R(bit)` instead). A
  deliberate deviation from the images, not an oversight; revisit if the
  Windows pass finds it jarring.
- **Formula alt text keeps ASCII underscores** (`h_t`, `ERP_J`, `L_FSPL`,
  `d_FZ`, `T_D` ...) by decision, not omission: it is a plain-text
  transcription that also feeds the clipboard, and most of those subscripts
  have no glyph at all, so a partial conversion would read worse.

Pre-PR / release items, none of them Linux-specific:
- **Version is still 1.1.0** in five places — `CMakeLists.txt:2`,
  `frontend/linux/CMakeLists.txt:5`, `frontend/linux/src/main.cpp:13`,
  `frontend/macos/CMakeLists.txt:234` (`MACOSX_BUNDLE_SHORT_VERSION_STRING`)
  and `frontend/windows/.../Package.appxmanifest:19` (`1.1.0.0`). The built
  `.deb` is therefore `ewcalc_1.1.0_amd64.deb`. Bump with the changelog at
  release time, as in the v1.1.0 close-out.
- **No CI has run on `dev/v1.2.0` at any point.** `ci.yml` triggers on push
  only for `main` and `v*` tags, plus PRs targeting `main`, so every commit
  on this branch is verified locally only. Opening the PR is the first real
  CI signal, and packaging steps stay tag-gated even then —
  `workflow_dispatch` is the escape hatch if the AppImage/deb changes want
  exercising before a tag.
- Both lint scripts now run on the Linux box and pass clean
  (`lint-linux.sh`, `lint-cpp.sh`); cppcheck and clang-tidy are installed
  user-space there, not system-wide.

## Session Close-out 2026-09-12 (Windows UI pass) [DERIVED]

Final Windows pass over the thirteen-page reference library, closing the
UI-pass gate for #82–#87. Core build warning-free with 14/14 tests, WinUI
solution warning-free, `dotnet format style --verify-no-changes` clean. All
thirteen pages driven through UIA: 93/93 formula and diagram images load,
all 67 formula PNGs and 23 diagrams staged into the package, every page
reviewed visually, every page re-checked at 860 px and 700 px. Calculator
outputs unchanged, the "Comms Jamming" relabel is live, and formula copy
still yields `std   |   log`.

Fixed this session (all pushed to `dev/v1.2.0`):
- `0661674` — formula pairs shrink to fit, completing 1e983c1 on WinUI.
  The audit gave WinUI `MaxWidth` + `Stretch="Uniform"` believing it
  responsive, but the pair sat in a horizontal `StackPanel`, which measures
  children with unbounded width: `MaxWidth` only caps upscaling, so nothing
  ever shrank and at the 860 px default the radar-range log form clipped
  mid-equation. Same class of mistake as Qt's fixed 560-logical cap — a
  sizing rule that cannot actually respond to the width on offer.
- `848ad92` — formula columns aligned per section, closing the WinUI half
  of the flow-layout gap. See Known Gaps for the design and the
  glyph-size trade-off it accepts.

Carried items from the Linux close-out, all three resolved:
- **Font coverage — CLEAN.** `Rⱼ` (U+2C7C) and the U+2090 subscripts
  (`Gₛ Gₘ Rₜ Rₘₐₓ`) render correctly in both Segoe UI and the monospace
  face; no tofu. Checked by pixel-cropping the named rows: Jamming
  (`Gₛ vs Gₘ`, `Ranges`), RCS (`Range scaling`, now `⁴√σ`), Doppler &
  Resolution (`Resolution cell`), plus the Location/Digital prose seen in
  the page review.
- **Narrow-window check on Radar & Detection — this is where the clipping
  bug surfaced**, found and fixed as `0661674` above. The prediction that
  WinUI's `MaxWidth`/`Uniform` "should shrink correctly" was wrong, for the
  StackPanel reason above.
- **Uppercase-subscript caveat — not jarring in practice.** The typeset
  masters keep uppercase subscripts while the prose uses lowercase glyphs
  and the parenthetical forms; side by side in a row the difference reads
  as ordinary typographic variation, not as an error. Left as-is; reopen if
  the user disagrees on sight.

Carried into the next session:
- The formula-column restructure on **Linux and macOS** — the only known
  parity divergence left, and the last thing before the milestone PR.
  Details and the accepted trade-off are in the Known Gaps entry.

## Provenance Framing & Formula Fidelity [OPEN]
- Found 2026-09-06 while pinning #68's first citation: Adamy EW103
  Sec 4.5.3 p. 110 gives digital dynamic range as DR = 20·log10(2^n)
  = 6.02·n, while libew's digital_dynamic_range() returns the full-scale
  sinusoid SQNR 6.02·n + 1.76 (Walden). Both are standard; they differ by
  a constant 1.76 dB and answer slightly different questions. Left as-is
  for now — no code or doc change made.
- DR delta RESOLVED 2026-09-06 by offering both quantities:
  digital_dynamic_range() now returns the 20·log10(2^N) level ratio
  (Adamy EW103 4.5.3) and a new digital_sqnr() returns 6.02N + 1.76
  (Walden); the Receiver pane shows both rows. Semantic-identity issue,
  not precision — the name promised the level ratio.
- FIDELITY DOCKET CLEAR (2026-09-06): all five #68 deltas resolved —
  DR (both offered), beamwidth (29000 adopted), horizon (4.122 kept),
  both location CEP items (closed via Wegner: ours is Eq. 24a). The
  full formula-fidelity sweep remains as future assurance work, but no
  known deltas are pending decisions.
- DECIDED 2026-09-06 (side chat): framing (b) — ewcalc implements the
  standard formulas, inspired by and audited against Adamy's EW 101
  series and other authoritative resources. Expressed as a citation
  precedence rule:
  1. PRIMARY: the authoritative source the implementation actually
     follows (Friis, Walden, Shnidman, IEEE Std, ITU-R, ...).
  2. EW-SERIES ANCHOR: EW102 or EW103.
  3. EW101 only as fallback, and always annotated when its
     rule-of-thumb form differs from the implemented one.
  Book-vs-code deltas are documented differences at the definition
  site, not bugs (unless the implemented form is itself wrong).
- Fresnel-crossover finding (side chat 2026-09-06; book location
  corrected during the sweep): EW101's /75000 vs the /24000 form is NOT
  a unit change — two breakpoint definitions a factor of π apart:
  4·h₁·h₂/λ (EW101 rule of thumb) vs 4π·h₁·h₂/λ (the FSPL/two-ray
  intersection, ≈/23900, conventionally /24000 — found in EW103
  Sec 5.6 p.135, not EW102 as first guessed; Adamy explicitly chooses
  it because it equates LOS and two-ray attenuation). ewcalc implements
  this definition, correct for its regime-selection use. Do NOT
  "correct" the constant to EW101's. Recorded on #68.
- Horizon constant RESOLVED 2026-09-06: keep the exact k=4/3 value
  4.122 — both parties cite the same model and 4.11 is Adamy's
  rounding; fidelity to the shared model outranks the book's
  arithmetic. Documented difference stands, no code change.
- Nomograph method note (2026-09-06): Adamy EW103 Sec 5.7 (knife-edge)
  and nearly all of Sec 6.5 (bulge/horizon) work by nomograph, not
  closed form; libew implements Lee (1982) and the standard 4/3-earth
  algebra. Method difference documented at the definition sites.
- Beamwidth constant RESOLVED 2026-09-06: 29000 adopted (Adamy EW103
  Sec 3.7 p.70 — his stated choice among rule-of-thumb constants; no
  precision at stake, fidelity to the anchor text wins). 0.15 dB output
  shift, CHANGELOG'd. Also verified: Adamy EW101–EW103 never define
  dBi↔dBd — that conversion cites IEEE Std 145 alone.
- Location primaries RESOLVED 2026-09-06 against Wegner, RAND R-722-PR
  (1971) itself (free PDF at rand.org/pubs/reports/R0722.html; OCR'd
  locally): the implemented 0.59·(σs+σl) IS Wegner Eq. (24a) p.14 (max
  error 1% for σs/σl ≥ 0.5), and Adamy's 0.75·√(a²+b²) is Wegner
  Eq. (30) p.15 — the rotation-free 10%-error shortcut. Same primary,
  ours the tighter form → that fidelity item is CLOSED (keep 0.59).
  The 1.2·R·tan(σθ) and c·σt·R/(2B) rules have no closed-form twin in
  Wegner (he treats DF/TOA rigorously via Cramér-Rao covariance and
  isocontour charts, Secs III/IV) — both now cite their standard-
  rule-of-thumb status with Wegner as the rigorous treatment. Zero
  [OPEN] markers remain repo-wide.
- Follow-up: full formula-fidelity sweep of all libew functions against
  the books (superset of #68's pins; sequence: fidelity sweep → pins).

## Known Gaps [OPEN]
- Gaps are otherwise filed as GitHub issues on sight (see milestones
  above). The former entries — WinUI3 colour-coding (#62) and the macOS
  `EWCALC_BUILD_FRONTEND` no-op (#66) — are both closed.
- [RESOLVED 2026-09-12] Linux sidebar icons need Qt's SVG plugin at
  runtime. Found 2026-09-09 on Ubuntu 24.04; declared in AGENTS.md, fixed
  for the AppImage (cc933f6), and the `.deb`/`.rpm` path now closed —
  `CPACK_DEBIAN_PACKAGE_DEPENDS` gains `libqt6svg6` (verified to carry both
  `iconengines/libqsvgicon.so` and `imageformats/libqsvg.so`) and
  `CPACK_RPM_PACKAGE_REQUIRES` gains `qt6-qtsvg`. A built `.deb` was
  inspected to confirm the control file carries them. Also added
  `CPACK_DEBIAN_PACKAGE_RECOMMENDS=qt6-gtk-platformtheme`: without
  `platformthemes/libqgtk3.so` Qt never learns the desktop's icon theme and
  *no* theme icon resolves, SVG or not — but the app is fully usable
  without it, hence Recommends. Its RPM equivalent is deliberately not
  listed: the package name varies by distro and was not verified on a real
  Fedora/openSUSE box.
- [RESOLVED 2026-09-13 — closed on macOS, all three now aligned] Formula rows used a flow
  layout, not columns, on all three frontends (WinUI `StackPanel`
  Horizontal, Linux `QHBoxLayout` + stretch, macOS HStack): each row's log
  form started wherever its own standard form ended, so a multi-row
  section had ragged log forms — measured at a ~330 px spread on
  Propagation, 287 on Link Budget. The v1.2.0 vision ("one equation per
  row") and #76 ("equation columns") both want columns.
  FIXED ON WINUI 2026-09-12 (user-sequenced: fix where it can be
  verified, leave the frontends this machine cannot build): one Grid per
  section, standard forms in a shared Auto column (capped 400 px) and log
  forms in the star column beside them, so the Auto column sizes to the
  section's widest standard form and every log form in that section lands
  on one left edge. Diagrams, value rows and formula headers span both
  columns, so interleaving order is unaffected. Each form sits in its own
  DownOnly Viewbox — a Grid cell hands its child a finite width, so a form
  scales down only when its column is too narrow and natural size stays
  the ceiling. Verified: Propagation's log edges collapsed from six to one
  per section, no clipping or horizontal scrollbar on any of the thirteen
  pages at 860 px or 700 px, copy buttons intact on both row kinds.
  Note the trade-off the column model accepts: at widths where a log form
  must shrink, it no longer matches its standard form's glyph size — the
  pair-scaled-as-a-unit behaviour only held while the forms were ragged.
  FIXED ON LINUX 2026-09-13, same model: one QGridLayout per section with
  the standard forms in a shared column and the log forms in the stretch
  column beside them; value rows span both form columns and diagrams span
  all four, so interleaving order is unaffected. Measured before/after on
  the standard-form widths that drive the ragged edges: One-Way Link spread
  280 px, RCS Simple Shapes 190, Spread Spectrum 133, Range Equation 116 —
  all now one left edge per section. Two Qt-specific traps worth recording:
  a widget added to a layout *with* an alignment flag is handed only its
  sizeHint and never fills the cell, so the images have to be added
  unaligned and position their own pixmap; and QLabel *clips* a pixmap
  wider than the widget, so FormulaImage now scales in paintEvent rather
  than holding a pre-scaled pixmap — the stand-off J/S line was losing its
  trailing "− 10 log₁₀ σ(m²) dB" whenever the layout shrank the label
  before its pixmap caught up. The standard-form cap is 300 px, not WinUI's
  400: on Linux the log forms are the wide ones, and at 400 the Friis log
  was starved to 137 px of ink against 188 at 300. Verified all thirteen
  pages at 1180 px and 980 px — no horizontal scrollbar, no clipping, copy
  buttons on-screen and working; cppcheck clean, 14/14 tests.
  macOS is now the only frontend still on the flow layout.
  At any width that fits, both render at natural size and still match.
  REMAINING: the same restructure on Linux (`ReferencePage.cpp`,
  QFormLayout → per-section QGridLayout) and macOS (`ReferenceView.swift`,
  HStack → Grid/LazyVGrid) — neither builds on the Windows box, so they
  belong to a session on those machines, each with its own UI pass. Until
  then the three frontends differ on this detail.
  FIXED ON MACOS 2026-09-13, same model in SwiftUI terms: each RefSection
  computes a shared standard-form column width (widest standard form in
  the section, capped 400 pt) at load; every formula row places its
  standard form in a leading .frame(width: stdColWidth) so all log forms
  in a section land on one left edge. Forms SHRINK, never stack, when a
  column is tight (the first draft kept a ViewThatFits stacking fallback;
  live driving showed it engaged at the 800 pt default, diverging from
  the WinUI/Linux behaviour — removed). Verified live via the newly
  granted Accessibility control: drove the sidebar by AX row selection
  and screenshotted Propagation / Jamming / Radar & Detection; columns
  align, the stand-off J/S shrinks legibly into its column.
  BONUS PARITY FIX found the same way: macOS ValueRow clamped values to
  one 16 pt line, truncating long prose notes with an ellipsis — the
  value-wrap fix WinUI and Linux received in their passes had never
  reached macOS. Now wraps (fixedSize vertical + minHeight).
- [RESOLVED 2026-09-09] The Windows box's VS 18 2026 install was damaged,
  not merely stale — a strictly worse case than the vswhere lag AGENTS.md
  records, and worth recognising if it recurs after an in-place upgrade.
  Symptoms: `vswhere` reported the instance `isComplete: False`,
  `isLaunchable: False` with **zero** workload packages and an empty
  `%ProgramData%\Microsoft\VisualStudio\Packages\_Instances`, so CMake
  refused to auto-select the generator ("the instance is not known to the
  Visual Studio Installer"); separately, no .NET SDK was present at all
  (runtime only, no `MSBuild\Sdks\Microsoft.NET.Sdk`), failing restore of
  both `ewcalc-winui.csproj` and `ewpresenter.net.vcxproj` with MSB4236.
  The MSVC C++ payload was intact throughout. Fix: VS Installer
  `setup.exe repair --installPath <path> --passive --norestart`, which
  restored the instance metadata and installed a .NET SDK; Windows
  rebooted during it. Afterwards `cmake --preset release` configures
  unpinned again, so the no-pin rule in AGENTS.md stands unchanged — the
  `CMAKE_GENERATOR_INSTANCE` pin used mid-diagnosis was a temporary
  crutch and is not in any committed file. Note the repair installed only
  .NET SDK 10.0.401; the net8.0 target still builds under it, but CI
  (windows-2022 at the time) used the .NET 8 SDK, so this box and CI now differ. The
  one local-only symptom of that divergence is a benign NETSDK1198
  "publish profile 'win-x64' was not found" warning from SDK 10 — it does
  not appear on CI and is unrelated to #73.
  - `MainWindow.cpp`'s `addPage` sources nav icons from
    `QIcon::fromTheme`, and current GNOME themes (Adwaita 46+, Yaru) ship
    most of those names *only* as SVG — several only in their `-symbolic`
    form. Without Qt SVG (`libqsvgicon.so` iconengine + `libqsvg.so`
    imageformat) `fromTheme` fails silently and the sidebar renders just
    the handful of names the theme still carries as PNG. Nothing errors;
    the icons are simply absent.
  - DONE 2026-09-09: AGENTS.md's Linux prerequisite named only
    `qt6-base-dev`, which does **not** pull in Qt SVG on Debian/Ubuntu;
    now reads `qt6-base-dev libqt6svg6` and explains the silent failure.
    Same trap on a minimal aqtinstall setup, where `qtsvg` is a separate
    *archive* (`--archives qtsvg`; it is not a `-m` module) — also noted.
  - DONE 2026-09-09: the AppImage packaging gap was real, and worse than
    predicted. `linuxdeploy-plugin-qt` selects plugins from what the
    binary links, and `ewcalc` never links Qt6Svg (the dependency is a
    pure runtime theme lookup), so the packaged sidebar rendered with
    **no icons at all** — not merely the SVG ones. Two plugins were
    missing: `iconengines/libqsvgicon.so` (themed SVG entries go through
    the icon *engine*; the `libqsvg.so` imageformat the plugin does bundle
    is not sufficient) and `platformthemes/libqgtk3.so`, without which
    `QIcon::themeName()` is empty inside the AppImage and no theme icon
    resolves, PNG included. Fixed in `scripts/build-linux.sh` with
    `EXTRA_QT_MODULES="svg;gtk3"` + `DEPLOY_PLATFORM_THEMES=1`; verified
    by building an AppImage and launching it — all 11 nav icons render.
  - STILL OPEN: the `.deb`/`.rpm` path. CPack does not declare a Qt SVG
    dependency, so an installed package on a machine without `libqt6svg6`
    hits the same silent icon loss. Not yet reproduced or fixed.
- AGENTS.md context trim, complete.
  Raised by the 2026-09-07 fleet-wide AGENTS.md audit (durable vs
  on-demand context). AGENTS.md is imported eagerly by CLAUDE.md, so all
  of it is paid in every session in this repo; docs/ costs nothing until
  read. Sizes measured, line numbers current as of that date.
  - DONE 2026-09-07: the three per-frontend sections (5,265 B) moved to
    `docs/ARCHITECTURE.md`; AGENTS.md went 16,380 -> 11,410 bytes.
  - [DECLINED 2026-09-07] AGENTS.md:193-200, the GitHub-rulesets paragraph.
    Re-read: its last sentence is an operational rule — "Check a real CI run
    after pushing; the push's own success is not evidence" — earned by this
    repo being the only one of the six with required status checks and a
    bypass actor set to `always`. Behind a link it would not fire at the
    moment it matters. Proven the same day: three docs-only commits were
    pushed here with `Bypassed rule violations` reported, and the check was
    not made until afterwards.
  - [DERIVED 2026-09-07] That check, once made, was clean and explains itself:
    `ci.yml` and `codeql.yml` both carry
    `paths-ignore: ['**.md', 'docs/**', 'LICENSE']`, so a documentation-only
    push triggers no run at all. The three required checks could never have
    run for those commits, which is exactly the case the bypass actor exists
    for. Worth knowing before treating a missing run here as a failure.
- [RESOLVED 2026-12-14, dispatch run 355] **Packaging is untested on the
  floated runner labels** [2026-11-11]. Signing, notarization, MSIX, DMG and AppImage packaging
  run only on tags and `workflow_dispatch`, so the moves to
  `macos-latest` and `windows-latest` (#112) are proven for build and
  test only. Run `ci.yml` by `workflow_dispatch` once before the next
  tag.

## Build-Stack Standardization (2026-07-23) [DERIVED]
Cross-repo effort tracked in the fleet standards repo
([record](https://github.com/OldCrow/standards/blob/main/records/BUILD-STANDARDIZATION-PLAN.md)).
Commits: `25d1114` (`EWCALC_FRONTEND_CONFIG` fixed from a BOOL `option()` to
a `CACHE STRING`), `c8494fa` (CMakePresets.json schema 6, CMake minimum
bumped to 3.25, `frontend` extra preset). No Phase 3 work touched this repo
(app, not a library — see AGENTS.md CMake-standard deviations); its
AGENTS.md section checked post-Phase-3 and is still accurate.
