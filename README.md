<div align="center">

<img src="https://raw.githubusercontent.com/amule-org/amule/master/org.amule.aMule.png" alt="aMule logo" width="96" />

# aMule — NeRvOuX Edition

### version 0.6.0 · based on aMule 3.0.0

**A personal fork focused on the desktop experience — mostly on Windows.**

On the eD2k network this build is indistinguishable from stock aMule.
The fork tag exists only where a human reads it.

</div>

---

## What's different

Everything in this table is on top of the upstream tree this fork started from.
Nothing here changes the eD2k or Kad protocols. Version by version, with dates:
[`CHANGELOG-NeRvOuX.md`](CHANGELOG-NeRvOuX.md).

| Area | Change | Why it matters | Commit |
| :-- | :-- | :-- | :-- |
| **UI / Layout** | The seven main views are now dockable, floatable, closable wxAUI panes instead of siblings swapped in and out of a sizer. Layout is remembered between sessions, and a **View** menu toggles panes and resets the layout. | Transfers and Statistics can finally be on screen at once, and a pane can be torn off onto a second monitor. Transfers stays as the centre pane, so the layout can never end up empty. | [`c915ba7`](../../commit/c915ba7) |
| **Tray icon** | The chroma key in the tray artwork (pure red = transparent) is resolved to a real 8-bit alpha channel, and the icon is rescaled to the size Windows actually asks for (`SM_CXSMICON`), with a dilation pass so no magenta fringe bleeds into the edges. | The icon used to render as a jagged blob: 1-bit masking meant no edge could be anti-aliased, and 22×22 artwork was resampled by a non-integer factor on every machine. | [`be53f4b`](../../commit/be53f4b) |
| **Search** | Two more **File Type** entries: **Audio (HD)** — the lossless formats, DSD included — and **Videos (HD)** — a modern container whose name does not advertise an SD source, because a DVDRip remuxed into an mkv is still a DVDRip. Ten lossless extensions the type table had never heard of are recognised too. | eD2k has no file type for high definition, so these are internal pseudo-types translated to the real one before the packet goes out and used to narrow the results here. The same mechanism `Arc` and `Iso` have always used, so they cross EC unchanged: `amulecmd --type AudioHD` works. | |
| **Playlist import** | **Tools → Import a playlist**: reads a JSON playlist and searches the network for each track in turn, then offers the best lossless candidate per track in a review list. Ticking is the user's; nothing is downloaded automatically. A right-click opens any track in the ordinary search panel with the same keywords. | Names on this network are written by whoever shared the file, so the best match for a track is regularly a sped-up edit, a live take or an album that merely contains it. No filter can tell those apart from a file name — a person has to look, which is why this proposes rather than downloads. Results already downloading, shared or cancelled are skipped. | |
| **Colour scheme** | A **light / system** setting in Preferences → Interface. The dark scheme is **no longer built by default**: it lives behind `-DENABLE_DARK_THEME=YES`, with both branches kept compiling. | Painting a dark UI on top of wxWidgets 3.2 means fighting the platform for every control it draws itself, and the bill came due — the group box alone took three attempts, the last of which left the search panel's buttons unpainted. wx 3.3 does this from the inside with `MSWEnableDarkMode()`; the switch goes back on when that is out of alpha. | [`d59c178`](../../commit/d59c178), [`1dbe89f`](../../commit/1dbe89f) |
| **Downloads** | The **Progress** column is one filled bar instead of eMule's chunk map. | The map drew a coloured block per part — blue by source count, red for the parts nobody has — which at 170 pixels across twenty rows reads as speckle rather than as progress. The per-part detail is still in the file detail dialog. The bar also stopped being cached in a per-row bitmap refreshed every five seconds, so it is now always in step with the percentage printed on it. | [`fa9b5be`](../../commit/fa9b5be) |
| **Attack surface** | Geolocation is off by default and no longer built: `ENABLE_IP2COUNTRY` defaults to `OFF`, and libmaxminddb is gone from every dependency list. The flag beside each peer is now a fixed Jolly Roger. | A country flag behind a VPN or a relay showed the exit node's country and nobody's own — decoration, paid for with a dependency, a database the user must fetch from MaxMind under an account, and a lookup per connecting client. `-DENABLE_IP2COUNTRY=YES` still builds the feature unchanged. | [`ca0f79e`](../../commit/ca0f79e), [`0aa8dcb`](../../commit/0aa8dcb) |
| **Preferences, About** | The preference pages got a 6 DIP row gap and 8 DIP of page padding, and both dialogs open at 1000×660 DIP, clamped to the screen and centred. | Every row used to sit against the next, and the dialog opened at exactly the size its tightest page demanded. The spacing is applied by walking each page's sizer tree, so the fifteen layout functions in the file shared with upstream stay out of the diff. | [`3ee602e`](../../commit/3ee602e), [`fc1a669`](../../commit/fc1a669) |
| **Search** | Per-theme result status colours, picked for contrast against the actual listbox background. All four states clear WCAG AA (≥ 4.5:1) on both light and dark. | The old code saturated one channel of the system text colour: pure green on white (1.37:1, effectively invisible), and on a dark theme every status collapsed to the same white. | [`47617df`](../../commit/47617df) |
| **Downloads, shared, search** | Context menu → **Copy selection to clipboard**, with **Plain text**, **CSV**, **JSON** and **HTML** submenus (Ctrl+C copies as plain text). Every column, every selected row, values exactly as shown on screen; JSON keys are stable and untranslated. | These lists are owner-drawn, so their cells hold no text and nothing could be copied out of them. Now a selection goes straight into a spreadsheet, a report or a script. | [`9f4922b`](../../commit/9f4922b), [`5f2adcb`](../../commit/5f2adcb) |
| **About box** | A real dialog instead of a message box: selectable text, a **Copy** button, and a build block — wxWidgets compile-time *and* run-time, compiler, zlib, build date, config/temp/incoming paths, OS. | A version banner nobody can paste into a bug report is decoration. The two wx versions diverge more often than expected, and the mismatch explains bugs that look impossible from the source. | [`5f2adcb`](../../commit/5f2adcb) |
| **Shared files** | Context menu → **Open containing folder**, which reveals the file in Explorer (`/select`) or opens its directory when there is nothing to highlight. Windows only, compiled out elsewhere. | Getting from a shared entry to the file on disk meant reading the *Directory Path* column and navigating there by hand. | [`857d017`](../../commit/857d017) |
| **All lists** | **Auto-fit columns to window** in the column header menu: the visible columns are scaled to fill the list's width and follow it on every resize. Per list, remembered across restarts; dragging a divider hands control back. | Columns used to leave dead space on the right while the last one stayed cut off. Content-measuring auto-size is not an option here — the lists are owner-drawn, so their cells hold no text to measure. | [`f17f60d`](../../commit/f17f60d) |
| **Kad** | A dockable **Kad Routing Table** pane (View menu): the bucket tree drawn as an icicle plot — horizontal axis is the 128-bit ID space, each leaf filled by how full its bucket is — with the contacts of the selected leaf listed below (ID, address, version, liveliness, verified, age). | The routing table is the structure Kad actually runs on, and every client of this family exposes exactly one number from it: the node count. Read-only, local core only. | [`074a98d`](../../commit/074a98d) |
| **Identity** | `AMULE_FORK_NAME` / `AMULE_FORK_VERSION`, surfaced in the About box, the startup banner, the tray menu and the Windows version resource — and nowhere else. | Tells this binary apart from an upstream one without misreporting the client to the network. See [Network identity](#network-identity). | [`f4b49cf`](../../commit/f4b49cf) |
| **Attack surface** | UPnP is off by default and no longer built: `ENABLE_UPNP` defaults to `OFF`, and no build driver, packaging script or CI job turns it back on. libupnp and libixml are gone from every dependency list. | UPnP buys one convenience — asking the router to open a port — and pays for it with an XML/HTTP stack that parses SSDP announcements and device descriptions from anything on the LAN. Forwarding the port by hand once costs less. `-DENABLE_UPNP=YES` still builds the feature unchanged. | [`6afe9b3`](../../commit/6afe9b3) |
| **Build (Windows)** | [`compile.ps1`](compile.ps1): one command from a fresh checkout to `amule.exe`, driving CMake and Ninja through an MSYS2 MINGW64 shell. `-Bootstrap` installs the whole MSYS2 dependency set; `-All` widens the build to the daemon, remote GUI, webserver and utilities. | `scripts/compile.sh` assumes a POSIX shell, so on Windows there was no one-command build path at all. | [`fbd20d0`](../../commit/fbd20d0) |
| **Docs** | [`CLAUDE.md`](CLAUDE.md): build options, the MuleUnit/ctest workflow, and the architecture that spans several files — the one-tree-many-binaries target layout, the `Notify_*` layer between engine and wx, the EC protocol and its generated headers. | Also records the two silent footguns: a missing `po/POTFILES.in` entry, and the i18n CI drift gate. | [`29c2cd9`](../../commit/29c2cd9) |

## Building

**Windows** (MSYS2 MINGW64 — the driver installs the toolchain for you):

```powershell
.\compile.ps1 -Bootstrap     # first time only: installs the MSYS2 dependencies
.\compile.ps1                # builds build\src\amule.exe
.\compile.ps1 -All           # + amuled, amulegui, amuleweb, amulecmd, utilities
```

**Linux / macOS:**

```sh
cmake -B build -DBUILD_MONOLITHIC=YES -DBUILD_REMOTEGUI=YES
cmake --build build -j"$(nproc)"
```

`scripts/compile.sh` is the full build (every option on, plus ctest). Option list and install
layout are in [`docs/INSTALL.md`](docs/INSTALL.md); build and architecture notes in
[`CLAUDE.md`](CLAUDE.md).

Tests:

```sh
ctest --test-dir build --output-on-failure --timeout 10
```

## Network identity

The upstream version macros — `VERSION_MJR/MIN/UPDATE` and `MOD_VERSION_LONG` — are the ones
that go out on the wire: to servers via `ServerConnect.cpp`, to peers via `BaseClient.cpp`.
They are left exactly as upstream shipped them, so other clients see plain aMule 3.0.0.

`AMULE_FORK_NAME` / `AMULE_FORK_VERSION` are display-only and never transmitted. Bump the fork
version for changes made here; leave the upstream macros alone. The reasoning is spelled out in
[`src/include/common/ClientVersion.h`](src/include/common/ClientVersion.h).

## Upstream

This tree is a fork of the archived [`amule-project/amule`](https://github.com/amule-project/amule)
mirror. **Upstream aMule development lives at [amule-org/amule](https://github.com/amule-org/amule)**
— bugs that are not specific to the changes listed above belong there, along with releases,
discussions and the [documentation](https://amule-org.github.io).

The original project README is preserved at [`README.old.md`](README.old.md).

aMule is free software under the [GNU GPL v2 or later](COPYING); this fork keeps the same
licence and the aMule Team copyright headers.
