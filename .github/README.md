<div align="center">

<img src="https://raw.githubusercontent.com/amule-org/amule/master/org.amule.aMule.png" alt="aMule logo" width="96" />

# aMule — NeRvOuX Edition

### version 0.8.5 · based on aMule 3.2.0 (amule-org master, 2026-12-27)

**A personal fork focused on the desktop experience — mostly on Windows.**

On the eD2k network this build is indistinguishable from stock aMule.
The fork tag exists only where a human reads it.

</div>

---

## How this fork is kept

The base is the whole of upstream [amule-org/amule](https://github.com/amule-org/amule), taken as
it is. The fork is a thin layer on top: only things upstream does not do. When upstream ships a
feature that does the same job as one of ours, theirs stays and ours goes — the list of what was
dropped that way, and why, is in [`CHANGELOG-NeRvOuX.md`](../CHANGELOG-NeRvOuX.md).

Fork code lives in its own files wherever it can; edits inside upstream files are small hooks
marked `NeRvOuX`. Upstream's own README is untouched, at [`README.md`](../README.md) — this page
is `.github/README.md`, which GitHub shows in its place, so the two can never conflict.

## What's different

Nothing here changes the eD2k or Kad protocols.

| Area | Change | Why it matters |
| :-- | :-- | :-- |
| **Search** | Two more **File Type** entries: **Audio (HD)** — the lossless formats, DSD included — and **Videos (HD)** — a modern container whose name does not advertise an SD source. Seven lossless extensions upstream's type table lacks (`.alac .dsd .ofr .ofs .shn .tak .tta`) are recognised too. | eD2k has no file type for high definition, so these are internal pseudo-types sent as the base type and used to narrow that search's results. They cross EC unchanged: `amulecmd --type AudioHD` works. |
| **Playlist import** | **Import a playlist...** in the search panel: reads a JSON playlist and searches the network for each track in turn, then offers the best lossless candidate per track in a review list. Nothing is downloaded automatically. | The best match for a track is regularly a sped-up edit, a live take or an album that merely contains it; no filter can tell those apart from a file name, so it proposes and a person decides. |
| **Downloads, shared, search** | Context menu → **Copy selection to clipboard**, as **Plain text**, **CSV**, **JSON** or **HTML** (Ctrl+C copies plain text on every list). Every column, every selected row; JSON keys are untranslated. | A selection goes straight into a spreadsheet, a report or a script. |
| **Web UI** | **Why is it stuck?** in the detail of a download that is not moving: no source, the place in the queue, sources without the missing parts, no connection, no disk space, or LowID sources on another server, with a button to connect there. | aMule drops sources it has no way to reach and shows 0, the same as for a file nobody has. |
| **Web UI** | **Check** beside every search result: asks all the servers and Kad who has the file right now, and counts the sources that can be reached. | The count a search shows may be days old: a file with 5 sources may have none. |
| **Attack surface** | Geolocation is off and not built: `ENABLE_IP2COUNTRY` defaults to `OFF` and libmaxminddb is not installed, so there are no country flags and no MaxMind database to fetch. | A lookup per connecting peer and a database fetched under an account, for a flag that behind a VPN or relay shows the exit node's country and nobody's own. |
| **Attack surface** | UPnP is off and not built: `ENABLE_UPNP` defaults to `OFF`, `compile.ps1` installs no libupnp, and the preferences show no UPnP controls at all. | UPnP lets anything on the LAN ask the router to open ports, and libupnp has a long CVE history. Forwarding the port by hand once costs less. |
| **Attack surface** | PCP is off and not built either: the fork option `ENABLE_PCP` defaults to `OFF`, so nothing asks the router to open the IPv6 firewall. | PCP is the successor of the same idea as UPnP: software on the LAN opening ports on the router. |
| **Identity** | `AMULE_FORK_NAME` / `AMULE_FORK_VERSION`, in the About box, the startup banner, the tray menu and the web UI — and nowhere else. | Tells this binary apart from an upstream one without misreporting the client to the network. See [Network identity](#network-identity). |
| **Build (Windows)** | [`compile.ps1`](../compile.ps1): one command from a fresh checkout to `amule.exe`, in the MSYS2 **CLANG64** environment upstream's CI uses. `-Bootstrap` installs the dependencies; `-All` adds the daemon, remote GUI, amuleapi and utilities. | `scripts/compile.sh` assumes a POSIX shell. |
| **Build (Docker)** | [`packaging/docker`](../packaging/docker): a Dockerfile for amuled, amuleapi and amulecmd on top of the `ngosang/amule` image, and an example `docker-compose.yml`. | The daemon on a server, built from this source with one command. |
| **Docs** | [`CLAUDE-NeRvOuX.md`](../CLAUDE-NeRvOuX.md): build, tests and the architecture that spans several files, loaded through upstream's `AGENTS.md`. | |

## Building

**Windows** (MSYS2 CLANG64 — the driver installs the toolchain for you):

```powershell
.\compile.ps1 -Bootstrap     # first time only: installs the MSYS2 dependencies
.\compile.ps1                # builds build\src\amule.exe
.\compile.ps1 -All           # + amuled, amulegui, amulecmd, amuleapi, utilities
```

**Linux / macOS:** see upstream's [`docs/INSTALL.md`](../docs/INSTALL.md); add
`-DENABLE_UPNP=NO` only if you changed the fork's default.

For the daemon in Docker, from the root of the repository:

```bash
docker build -t amule-nervoux -f packaging/docker/Dockerfile .
```

## Network identity

The upstream version macros — `VERSION_MJR/MIN/UPDATE` and `MOD_VERSION_LONG` — are the ones
that go out on the wire, to servers and to peers. They are left exactly as upstream shipped them.
`AMULE_FORK_NAME` / `AMULE_FORK_VERSION` are display-only and never transmitted; the reasoning is
in [`src/include/common/ClientVersion.h`](../src/include/common/ClientVersion.h).

## Upstream

**aMule development lives at [amule-org/amule](https://github.com/amule-org/amule)** — bugs that
are not specific to the changes listed above belong there, along with releases, discussions and
the [documentation](https://amule-org.github.io).

aMule is free software under the [GNU GPL v2 or later](../COPYING); this fork keeps the same
licence and the aMule Team copyright headers.
