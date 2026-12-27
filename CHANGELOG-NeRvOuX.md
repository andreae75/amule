# Changelog — aMule NeRvOuX Edition

Every version of the fork, newest first. Only what this fork changed on top of
the upstream tree; upstream aMule's own history is in
[`docs/CHANGELOG.md`](docs/CHANGELOG.md), which is theirs and not ours to edit.

**The filename is deliberate — don't rename this to `CHANGELOG.md`.** Upstream
keeps its changelog at `docs/CHANGELOG.md` today, but the root `CHANGELOG.md` is
precisely the path it would take if it ever promoted that file, and a merge
conflict in a file that is 100% fork-owned is pure noise. A name upstream will
never pick can never collide on a sync.

The fork version (`AMULE_FORK_VERSION`) is display-only and never goes out on
the network — see [Network identity](.github/README.md#network-identity). Dates are the
date of the version bump commit.

## 0.8.5 — 2026-12-27

**Resync onto amule-org master (aMule 3.2.0 +907, 2026-12-27)** — 147 upstream commits. Up to
2000 categories, reachable from every GUI, an upload queue view in the desktop GUI and the web UI,
more result pages from the connected eD2k server, filters for canceled and fake search results,
quoted phrases in searches, the license texts in the About pages, a dead server connection noticed
with TCP keepalive, and more uTP and NAT traversal over IPv6. Conflicts: upstream's `CLAUDE.md` is
now a link to its `AGENTS.md`, so the fork's notes moved to `CLAUDE-NeRvOuX.md` (imported by a
one-line `NeRvOuX` hook at the end of `AGENTS.md`); `AboutDialog.cpp` and `PartFile.h` includes and
fields; the Italian translation.

### Fixed
- **The playlist import keeps the category as `uint32`**, like the rest of upstream, so categories
  above 255 are not cut.

### Added
- **"Why is it stuck?" in the web UI.** The detail of a download that is not moving says why: no
  source, the place in the sources' queues, sources without the missing parts, no connection, no
  disk space, or sources with a LowID on another server, which aMule finds and then drops. For those it names the server and offers to
  connect to it. In the API: `lowid_sources_by_server` in `GET /downloads/{hash}`.
- **The fork version in the API and in the web UI's About page.** `GET /version` has a `fork` object
  with the name, the version and the last resync; the version beside it is upstream's, "GIT".
- **"Check" in the web UI's search results.** The source count of a result may be days old. The
  button asks every server and Kad who has the file right now and says how many sources can be
  reached, or on which other servers they are, without downloading anything. It works on the
  selected results too, three at a time. In the API: `POST` and `GET
  /search/results/{hash}/sources`.
- **Docker.** `packaging/docker` has a Dockerfile for the daemon, the API and the command line
  client on top of the `ngosang/amule` image, with an example `docker-compose.yml`. It also adapts
  that image's start-up script to the current password format: without it the web UI stays down
  from the second start on.

## 0.8.4 — 2026-12-20

### Added
- **The About box says when the fork was last resynced.** A line under the fork version gives the
  date, the amule-org commit it was rebased onto and its `git describe`
  (`AMULE_FORK_BASE` in `ClientVersion.h`, to update with every resync).
- **The web UI says it is the fork.** The window title, the toolbar and the sign-in page show
  "NeRvOuX Edition" and the version, read from `AMULE_FORK_VERSION` at build time.

## 0.8.3 — 2026-12-20

**Resync onto amule-org master (aMule 3.2.0 +760, 2026-12-20)** — 77 upstream commits, no
conflicts. More IPv6 and NAT traversal (IPv6 server status, QUIC and handoff frames over IPv6),
extra upload slots while the upload is below its limit, shares that skip links when following
symlinks is off, `.part.met` files left alone at shutdown when unchanged, the remote GUI's first
update sent in pages, and more in the web UI and API (media filters in search, banning a client
for uploads).

### Removed
- **The fork's fix for an empty server message.** Upstream made the same change in #2909
  (`if (size < 2)`), so the `NeRvOuX` hook in `ServerSocket.cpp` is gone and the file is
  upstream's again.

## 0.8.2 — 2026-12-13

### Fixed
- **No more reconnect loop on an empty server message.** A server that sends an empty line as its
  own `OP_SERVERMESSAGE` (2 bytes) was dropped as sending a corrupt packet, and aMule reconnected
  at once, several times a second. Seen with Nordic-Server. The check comes from upstream.

## 0.8.1 — 2026-12-13

**Resync onto amule-org master (aMule 3.2.0 +683, 2026-12-13)** — 117 upstream commits, with
conflicts only where the fork had gated PCP. Mostly IPv6 and NAT traversal (client UDP now goes
over IPv6 too), stability fixes around `known.met`, shared folders, the upload queue and Kad, a
runtime log level in place of verbose logging, repeating a search in its own tab, and faster
download-queue and shared-folder handling.

### Changed
- **PCP is kept out in a new way.** Upstream reworked it into one manager per port, so instead of
  `#ifdef`s the fork now builds its own `NeRvOuXNoPCP.cpp`, a manager that does nothing, when
  `ENABLE_PCP` is off. No PCP code is built into the programs, as before, and `amule.cpp` and
  `amule.h` are upstream's again.

## 0.8.0 — 2026-12-05

**Resync onto amule-org master (aMule 3.2.0 +566, 2026-12-05)** — 173 upstream commits, with one
conflict, in the preferences dialog. The big change is the network: upstream now builds and turns
on, by default, native IPv6, the uTP and QUIC transports and NAT traversal between two LowID
peers, and the fork follows it. The rest is mostly fixes around these, plus shared folders that
come back after going missing, a daemon that keeps answering while shares are reloaded, file names
on two lines in the web UI on phones, Backspace removing list rows, and new Linux packaging.

### Changed
- **IPv6, uTP, QUIC and NAT traversal are on**, as upstream. Building needs ngtcp2 with GnuTLS
  (`compile.ps1 -Bootstrap` installs it). An existing build folder keeps its old choices: configure
  it again with `compile.ps1 -Clean`.

### Added
- **`ENABLE_PCP`, off by default.** Upstream added PCP to open an inbound IPv6 pinhole on the
  router; like UPnP it stays out of the fork, sources and all, and the preferences show no router
  controls.

## 0.7.1 — 2026-11-21

**Resync onto amule-org master (aMule 3.2.0 +393, 2026-11-21)** — the first one done as a plain
`git rebase upstream/master`, with one conflict, in the translation catalogs. Upstream's 67 new
commits are mostly reliability: sources kept after a corrupt part and requests budgeted per peer,
peers in 39/8 and at IPs ending in .0 accepted, about twenty Kad fixes (publishing, buddies,
firewall check, flood limits, hardened stored sources), better LowID callbacks, the client view
showing how each connection was made with A4AF origins kept per file, a redesigned Preferences
dialog, and IPv6 ranges and bare CIDR lines in the IP filter. EC passwords are no longer taken on
the command line (`amuled --set-ec-pass-stdin`, `amulecmd --password-stdin`).

### Added
- **Search by artist, album or title alone.** With the name field empty, the Artist, Album and
  Title fields become the search words and stay filters as well; Start enables as soon as any of
  them has text. eD2k and Kad search by keywords only, so upstream left Start off.

### Fixed
- **`amulegui` builds again with the fork's features.** The playlist importer works on the local
  core's search results, so it is now `amule` only; its button is not built into `amulegui`.
- **Audio (HD) and Videos (HD) moved to the end of the File Type list**, after upstream's own
  entries, so upstream's indices and its `SearchFormTest` stay unchanged.

### Checked
- UPnP stays out. Upstream added an IPv6 pinhole through IGD2 (#2466); it lives in
  `UPnPBase.cpp` and the `ENABLE_UPNP` blocks of `amule.cpp`, so a build with UPnP off still has
  none of it.

## 0.7.0 — 2026-11-15

**Resync onto [amule-org/amule](https://github.com/amule-org/amule) master (aMule 3.2.0 +326,
2026-11-14).** Until 0.6.0 the fork sat on the archived `amule-project/amule` mirror, five
months and some 1,870 upstream commits behind, and that mirror shares no history with the
active project. This version starts over from upstream as it is and replays the fork's own
work on top, under one rule: where upstream now does the same job, upstream's version stays and
ours is dropped. That keeps the fork a thin layer and the next resync a plain rebase.

### Kept (ported to upstream's code)
- **Audio (HD) / Videos (HD)** search types, now through upstream's `SearchPacketWriter` and
  its per-search result types; the seven lossless extensions upstream's table lacked.
- **Playlist import**, opened from an **Import a playlist...** button in the search panel:
  upstream no longer has a menu bar on Windows and Linux, so the Tools menu is gone.
- **Copy selection to clipboard** (text, CSV, JSON, HTML; Ctrl+C), rebuilt on upstream's
  `wxDataViewCtrl` lists. The formatting lives in `SelectionExport`, outside the list classes.
- **Fork identity**: the fork line is added to upstream's own About dialog.
- **`compile.ps1`**, now for MSYS2 CLANG64 and wxWidgets 3.3, as upstream's CI builds.

### Kept, against upstream's default
- **UPnP stays out.** Upstream builds it by default; here `ENABLE_UPNP` defaults to `OFF`,
  libupnp is not installed, and the preferences hide the UPnP controls instead of greying them.
- **Geolocation stays out.** Upstream builds IP2Country by default; here `ENABLE_IP2COUNTRY`
  defaults to `OFF` and libmaxminddb is not installed. Upstream's preferences already hide the
  IP2Country page when it is not built, so no flags and no MaxMind download. The 0.6 Jolly
  Roger in place of the flag is not carried over.

### Replaced by upstream's own version — to verify they do the job
- **Open containing folder / open with the associated program** (downloads, shared files) →
  upstream's **Show in file manager** and **Open**.
- **Light / dark / system colour scheme** → upstream's **Dark mode** setting.
- **Auto-fit columns to the window width** → upstream's **Fit column / Fit visible columns to
  contents** (on demand, not automatic).
- **Readable search-result colours on both themes** → upstream's result colouring.
- **One filled bar for download progress** → upstream's chunk map, now with a completed
  strip, the percentage printed on it and a legend.
- **Kad routing table pane** (bucket tree with the contacts of each bucket) → upstream's
  contact histogram and Kad lookup diagnostics on the Kad page.
- **About box with selectable text, Copy button and build information** → upstream's About
  dialog.
- **Roomier preference pages and dialog size** → upstream's preferences layout.
- **Tray icon chroma-key fix** → upstream's SVG tray icons rendered at native DPI.

### Dropped
- **Dockable panes (wxAUI)** — side-by-side and floating views, View menu, remembered layout.
  It rewrites the heart of `amuleDlg.cpp`, the file upstream changes most, and would conflict on
  every resync. Back to upstream's single-view window.
- **CI switched off** is no longer done by editing upstream's workflows (sixteen of them now);
  if wanted, Actions are turned off in the GitHub repository settings instead.

## 0.6.0 — 2026-08-15

### Added
- **Two more entries in the search File Type list: *Audio (HD)* and *Videos (HD)*.**
  The eD2k network has no file type for high definition — a search can ask for
  audio or for video and no more — so these are internal pseudo-types
  (`AudioHD`, `VideoHD`) carried in the search parameters, translated to the
  real type before the packet goes out, and used to narrow the results on this
  side. The same trick `Arc` and `Iso` have always used, so they travel over
  EC unchanged and work from `amulegui` and from `amulecmd --type AudioHD`.
  HD audio is the lossless formats, the DSD family included; HD video is a
  modern container **and** a name that does not advertise an SD source, because
  a DVDRip remuxed into an mkv is still a DVDRip. Ten lossless extensions the
  type table had never heard of (`.wv .tta .tak .shn .ofr .ofs .dsf .dff .dsd
  .alac`, plus `.mts` for video) were being dropped even by an ordinary audio
  search, and are now recognised.
- **Import a playlist** (Tools menu). Reads a JSON playlist — the shape Apple
  Music exports, forgivingly — and searches the network for each track in turn,
  one at a time because that is all `CSearchList` allows. What it finds goes
  into a review list with the best candidate per track: it proposes, the user
  ticks, and only then does anything reach the download queue. Names on this
  network are written by whoever shared the file, and the best match for a
  track is regularly a sped-up edit, a live take or an album that merely
  contains it — no filter can tell those apart from a file name, so a person
  has to look. Results already downloading, shared or cancelled are skipped and
  the row says so. A right-click opens the track in the ordinary search panel
  with the same keywords, for when the automatic pick is wrong.
- **A JSON reader** in `mulecommon` (`CJsonValue`), with the escapes, the
  surrogate pairs and the number formats RFC 8259 asks for, and access that
  never throws: a missing key or an index out of range gives the null value, so
  a caller can walk the shape it expects and check once at the end. Covered by
  `JsonReaderTest`; the playlist matching by `PlaylistTest`.

### Changed
- **The dark colour scheme is no longer built by default**, and Preferences →
  Interface now offers System and Light only. It is not gone: the whole thing
  is behind `-DENABLE_DARK_THEME=YES`, and both branches are kept compiling.
  The reason is that painting a dark UI on top of wxWidgets 3.2 means fighting
  the platform for every control it draws itself, and the bill came due — the
  group box alone took three attempts (`ecf72e9`, `7f5abb3` and its follow-up),
  the last of which left the search panel's buttons and choices unpainted and
  the panel unusable. wx 3.3 does this from the inside with
  `MSWEnableDarkMode()`; the switch goes back on when that is out of alpha and
  this tree builds against it. Note that with the option off,
  `MuleTheme::IsDark()` is false even under Scheme_System on a dark desktop:
  asking the OS is how a user who never chose a dark aMule ended up with one.

### Fixed
- **The search panel left the rows it had moved behind it.** Showing or hiding
  the extended parameters or the filter row relayouts the panel, and the strip
  a control vacates is not repainted on its own, so the group box caption and
  the row that moved down stayed on screen next to their new selves. Invisible
  while every surface was the same system grey, glaring once the panel went
  dark. `CSearchDlg` now refreshes after it relayouts.
- **A search with an OR or a NOT in it sent the internal file type onto the
  wire.** `CreateSearchData()` maps `Arc` and `Iso` to `Pro` before writing the
  packet, but the branch that handles boolean expressions wrote the unmapped
  string, which no server understands. Long-standing; found while adding the HD
  types, which would have leaked the same way.

## 0.5.0 — 2026-08-02

### Added
- **A light / dark / system colour scheme**, in Preferences → Interface.
  Defaults to System, which is also what a config file written before the
  option existed reads back as. The dark palette is sampled pixel by pixel
  from a reference theme rather than derived from a formula: the content is
  the lightest surface and the chrome recedes behind it. Lists, banded rows,
  column headers, panels, the toolbar, labels, the log pane, graphs, the AUI
  pane chrome and the Windows title bar follow it. **Menus, group box frames,
  combo dropdowns and native scrollbars do not** — those are painted by the
  OS theme, and wxWidgets 3.2 has no application-wide hook to redirect it, so
  the colours are pushed down the window tree by hand to the classes that
  honour them. wx 3.3 adds `MSWEnableDarkMode`; when it reaches a stable
  series it goes behind a version guard driven by this same option. Changing
  the scheme asks for a restart. (`d59c178`, `1dbe89f`)
- **Banded list rows** on every owner-drawn list, and **status-coloured text**
  in the download list — green only when data is actually arriving, not when a
  file is merely queued. On dark the band is a deep blue rather than a lighter
  grey: a brightness step subtle enough not to read as two lists stitched
  together is also too subtle to survive coloured text drawn on top of it.
  (`d59c178`, `1dbe89f`)
- **Copy the selection on every list.** The clipboard export written for the
  download list moved into `CMuleListCtrl`, so shared files and search results
  have it too — plain text, CSV, JSON, HTML, and Ctrl+C. JSON keys are spelled
  out per list so a language change can't rename them. (`5f2adcb`)
- **A real About dialog** instead of a message box: selectable text, a **Copy**
  button, and a build block — wxWidgets compile-time *and* run-time, compiler,
  zlib, build date, config/temp/incoming paths, OS. It opens at the size and
  position the preferences do, from one shared rule rather than two constants
  that happen to match. (`5f2adcb`, `fc1a669`)

### Changed
- **UPnP is off by default and no longer built.** `ENABLE_UPNP` now defaults to
  `OFF`, and no build driver, packaging script or CI job turns it back on;
  libupnp and libixml are gone from every dependency list. UPnP buys one
  convenience — asking the router to open a port — and pays for it with an
  XML/HTTP stack that parses SSDP announcements and device descriptions from
  anything on the local network. The feature itself is untouched:
  `-DENABLE_UPNP=YES` still builds it as before. (`6afe9b3`)
- **Geolocation is off by default and no longer built.** `ENABLE_IP2COUNTRY`
  now defaults to `OFF` and no build driver, packaging script or CI job turns
  it back on; libmaxminddb is gone from every dependency list, and the
  now-unused legacy `libgeoip-dev` went with it from the AppImage image. The
  country flag beside each peer was decoration that had largely stopped being
  accurate — behind a VPN or a relay it showed the exit node's country and
  nobody's own — and it cost a dependency, a database the user has to fetch
  from MaxMind under an account, and a lookup per connecting client. The
  feature itself is untouched: `-DENABLE_IP2COUNTRY=YES` still builds it as
  before. (`ca0f79e`)
- **The flag beside each peer is now the Straw Hat Jolly Roger**, the same one
  for everyone. It replaces nothing functional — with the country lookup
  compiled out there was no flag left to draw — and it needs no database. The
  *Show country flags for clients* setting became *Show a flag for clients*
  and still turns it off. It is stored under a new key
  (`/SkinGUIOptions/ShowClientFlag`) rather than upstream's
  `/eMule/GeoIPEnabled`, because the old one cannot be trusted: until this
  fork stopped building IP2Country, the preferences dialog forced that value
  to false on every construction with the check box greyed out, so an
  existing `amule.conf` holds a zero nobody chose. The flag shows in the peer
  lists — sources under a download, clients under a shared file — which is
  where the country flag used to be. (`0aa8dcb`, `7c3eb6c`)
- **The download list's Progress column is one filled bar** instead of eMule's
  chunk map. The map showed a coloured block per part — blue shaded by source
  count, red for the parts nobody has — which is more information than any
  other client puts in that column, and at 170 pixels wide across twenty rows
  it read as speckle rather than as progress. The per-part detail is still in
  the file detail dialog and the source counts are still in the Sources
  column. Side effect: the bar was cached in a per-row bitmap refreshed every
  five seconds because the map was expensive to draw; a rectangle is not, so
  the bar is now always in step with the percentage printed on it. (`fa9b5be`)

### Fixed
- **The preferences dialog was cramped in two ways**: every row sat against the
  next one, and the dialog opened at exactly the size its tightest page
  demanded. Rows now get a 6 DIP gap and pages 8 DIP of padding, applied by
  walking each page's sizer tree rather than by editing fifteen layout
  functions in a file shared with upstream. The dialog opens at 1000×660 DIP,
  floored by what the widest page needs and capped by the screen. (`3ee602e`)
- **Toolbar labels were unreadable on the dark scheme**, and so were check box
  and radio button labels. The native controls paint their own text in the
  system colour and never look at the window's: the toolbar needs
  `NM_CUSTOMDRAW` with `TBCDRF_USECDCOLORS`, and it has to read `uItemState`
  so a checked button — whose pale blue fill Windows still draws — keeps a
  dark label rather than a white one on blue. Check boxes and radio buttons
  have their visual styles switched off per control so they fall back to
  classic drawing, which takes the colour from the device context.
  (`1dbe89f`, `fc1a669`)

### Known issues
- **Group box frames and their labels are still native**, which on the dark
  scheme means a light frame and dark caption. Taking over the painting was
  tried and reverted (`40b02f5`): `wxStaticBox` computes a paint region that
  excludes the controls sitting inside the group, and replacing its paint
  handler loses that, so the box paints over its own contents and they come
  back only when something else invalidates them. The supported way through
  is a subclass overriding `PaintForeground()`.
- **The menu bar follows Windows, not the scheme.** It is drawn in the frame's
  non-client area and is not a window a colour can be set on; reaching it
  means the undocumented `WM_UAHDRAWMENU` messages.

## 0.4.0 — 2026-08-01

### Added
- **Auto-fit columns to window**, in the column header menu of every list. The
  visible columns are scaled to fill the list's width and follow it on every
  resize; remembered per list across restarts, and dragging a divider hands
  control back. Content-measuring auto-size isn't an option here — the lists are
  owner-drawn, so their cells hold no text to measure. (`f17f60d`)

## 0.3.0 — 2026-08-01

### Added
- **Kad Routing Table pane** (View menu). The bucket tree drawn as an icicle
  plot — horizontal axis is the 128-bit ID space, each leaf filled by how full
  its bucket is — with the contacts of the selected leaf listed below (ID,
  address, version, liveliness, verified, age). Read-only, local core only;
  `amulegui` says so instead of guessing. Every client of this family exposes
  exactly one number from this structure: the node count. (`074a98d`)
- The fork name and version in the About box. (`f8e5d52`)

## 0.2.0 — 2026-08-01

### Added
- **Copy the selection to the clipboard** from the download list, as plain
  text, CSV, JSON or HTML — every column, every selected row, values exactly as
  shown on screen. The list is owner-drawn, so until now its cells held no text
  and nothing could be copied out of them. (`9f4922b`)
- **Open containing folder** in the shared files context menu: reveals the file
  in Explorer (`/select`), or opens its directory when there is nothing to
  highlight. Windows only, compiled out elsewhere. (`857d017`)

### Changed
- The README is now the fork's home page, tracking what differs from upstream.
  (`5ecd400`)

### Fixed
- `compile.ps1` stopped killing aMule processes running from outside the build
  directory — it matched on process name, so it took down the user's own
  running client. It now matches on the executable's path. (`5efb5f1`)

## 0.1.0 — 2026-07-28

First tagged version of the fork.

### Added
- **Dockable pane layout** (wxAUI). The seven main views became dockable,
  floatable, closable panes instead of siblings swapped in and out of a sizer.
  The layout is remembered between sessions and a **View** menu toggles panes
  and resets it. Transfers stays the centre pane, so the layout can never end
  up empty. (`c915ba7`)
- `AMULE_FORK_NAME` / `AMULE_FORK_VERSION`, distinct from the upstream version
  macros that go out on the wire. (`f4b49cf`)
- [`compile.ps1`](compile.ps1): one command from a fresh checkout to
  `amule.exe`, driving CMake and Ninja through an MSYS2 MINGW64 shell.
  `scripts/compile.sh` assumes a POSIX shell, so on Windows there was no
  one-command build path at all. (`fbd20d0`)
- [`CLAUDE.md`](CLAUDE.md): build options, the MuleUnit/ctest workflow, and the
  architecture that spans several files. (`29c2cd9`)

### Fixed
- **Tray icon.** The chroma key in the tray artwork (pure red = transparent) is
  resolved to a real 8-bit alpha channel, and the icon is rescaled to the size
  Windows actually asks for (`SM_CXSMICON`), with a dilation pass so no magenta
  fringe bleeds into the edges. It used to render as a jagged blob: 1-bit
  masking meant no edge could be anti-aliased, and 22×22 artwork was resampled
  by a non-integer factor on every machine. (`be53f4b`)
- **Search result status colours**, per theme, picked for contrast against the
  actual listbox background — all four states clear WCAG AA (≥ 4.5:1) on light
  and dark. The old code saturated one channel of the system text colour: pure
  green on white (1.37:1, effectively invisible), and on a dark theme every
  status collapsed to the same white. (`47617df`)
