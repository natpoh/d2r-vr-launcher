# D2R VR Launcher

**Download: [D2R_VR_Launcher_Setup_0.3.7.exe](https://github.com/natpoh/d2r-vr-launcher/raw/main/download/D2R_VR_Launcher_Setup_0.3.7.exe)** (Windows, 2.5 MB, per user, no admin prompt;
SHA-256 `FF4B717CBBA32137D5F3770E250F6516F78C648F4863EF006CAE814B7AA52175`). Install it, pick a mod in the list and press **Play**: switching between the
VR mods is one click. The D2R VR Authentic installer also carries it.

A launcher for the two Diablo II: Resurrected VR mods — **D2R VR Authentic** (natpoh) and **D2R VR Unleashed** (bearstonem's d2r-pcvr) —
and any other D2RLoader mod. Both VR mods are **D2RLoader mods** (`<game>\mods\D2R-VR`, `<game>\mods\D2R-PCVR`): D2RLoader starts one mod per game start
(`D2RLoader.exe -mod <name>`), so **choosing the mod is the whole switch and the launcher moves no files**. It finds the game (Steam, Battle.net, or the folder you
pick), checks D2RLoader, lists the mods installed in that game, and starts the one you choose with the OpenXR runtime you choose for that start (the system's setting is never changed).

Read [docs/MOD_MANIFEST.md](docs/MOD_MANIFEST.md) first: it is the contract between the launcher and a mod's installer (`<game>\mods\<Name>\vrmod-manifest.json`).
No registration step: a mod's installer writes its manifest into its own mod folder; the launcher scans. The two VR mods have built-in profiles, so an install
without a manifest still shows up.

```
cmake -S . -B build -G "Visual Studio 18 2026" -A x64         # C++17, no third-party code (WinHTTP and ShellExecute are Windows'); the network is used only by `releases` / `install` and the window's install view and update check
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure         # no test touches the internet or a real game folder
vrmodlauncher mods --game "<game folder>"                     # what the launcher sees there
vrmodlauncher launch d2r-pcvr --game "<game folder>" --runtime vdxr [--dry-run]
vrmodlauncher releases [--game "<game folder>"] [--json]       # the newest D2R VR Authentic / Unleashed, and whether an update is available
vrmodlauncher install loader|authentic|unleashed --game "<game folder>" [--dry-run] [--no-run] [--accept-unverified]
installer\build_launcher_installer.ps1 -BuildDir build\Release  # D2R_VR_Launcher_Setup_<version>.exe, per user, no UAC
```

| Folder | |
|---|---|
| `src/` | the library (`vrml`): `mods` (discovery, D2RLoader check, runtimes, a start, settings), `launch`, `manifest`, `game`, `process`; `net`, `zip`, `install`, `releases`, `setup_run`, `install_run` (installing from the launcher; `install_run` runs the three pieces one after the other for the window and `--install-run`); the command line (`vrmodlauncher`); `versioninfo` (a plugin's version resource); the window (`D2RVRLauncher`: `gui_model`, `gui_install_model`, `gui_window`, `gui_install_view`, `gui_uninstall`) |
| `docs/MOD_MANIFEST.md` | the contract for a mod's installer |
| `docs/INSTALL_PATH.md` | installing D2RLoader and the two mods from the launcher: sources, proof, rights, what is missing |
| `schema/`, `examples/d2rloader-mods/` | the manifest schema; the manifests of the two mods (also the launcher's built-in profiles) |
| `installer/` | the launcher's own Inno Setup script, its build script and a test that runs it for real in a scratch folder |
| `tests/` | unit tests on a fake game folder, the manifest fixtures (`ok_*`, `bad_*`, `semantic_*`) |
| `tools/` | `check_schema.py` (schema ⇄ validator parity) and the tools of the older swap design |

## Installing from the launcher: `releases` and `install`

The launcher can install or update the three pieces itself: **D2RLoader** (the pinned 1.3.1-beta ZIP, checked against the two reviewed archive hashes and the three reviewed file
hashes, unpacked by the launcher's own ZIP reader, with backups, the player's `d2rloader.toml` and `mods\` kept, and a rollback if a move fails), **D2R VR Authentic** and **D2R VR Unleashed**
(each mod's own Setup, downloaded over https from its own host, proven by a published SHA-256 when there is one, started - elevated for Authentic - and followed by a look at whether the mod is
now in that game folder). `--dry-run` says what would be downloaded from where and what it needs, and stops. Where each piece comes from, how it is proven, what needs administrator rights,
and what is still missing: [docs/INSTALL_PATH.md](docs/INSTALL_PATH.md). The code: `src/net` (WinHTTP, https only, host list, size cap, cancel), `zip`, `install`, `releases`, `setup_run`, `cli_install`;
tests: `zip`, `net`, `install`, `releases`, `setup_run`, `cli_install` and `tools/install_smoke.py` (the real binary against a local web server). The window does the same through its install view (below).

## The older design: swapping files (still in the code)

Before D2RLoader's mod mode the two mods put the same file names into the same places of the game folder, and the launcher swapped the complete setup of one for
the other in a transaction (`activate`, `deactivate`, `verify`, `recover`, `import`, `import-settings`, `register`; [SPEC.md](SPEC.md)). That engine still works,
is tested (`engine_test`, `tools/e2e_switch.py` on a copy of a real install) and is what a mod without a `d2rloader_mod` manifest would use; the window does not use it.

Nothing here touches a real game folder unless you point `--game` at one; a start refuses while the game runs.

**Start the game once without mods first (0.3.4).** A fresh install has no `Saved Games\Diablo II Resurrected\Settings.json` yet (the game writes it on its first start), and a mod
started before that dies at the logo screen. So Play (any mod, any runtime) and `vrmodlauncher launch` first look for that file (the folder from Windows, `FOLDERID_SavedGames`;
Steam and Battle.net alike) and, when it is missing, start nothing: the window says "Start it once without mods (from Steam or Battle.net), create a character, quit, then press Play
again" with OK and **Start anyway**; the command line fails with `E_FIRST_START` (exit 32) unless `--skip-first-start-check` is given. `launcher.log` gets one line with the path checked.

**After bearstonem's review (0.3.5).** *System default* now means the runtime Windows has set: an `XR_RUNTIME_JSON` inherited from the launcher's own environment (setx, a wrapper)
is taken out of the game's environment (`env - XR_RUNTIME_JSON` in the plan; the window and `vrmodlauncher launch --runtime system` alike), and any other runtime choice still sets it.
Each known mod's card has its support link next to **Website** - **Discord** for both (Authentic https://discord.gg/7PHp8n6v9z, Unleashed https://discord.gg/DmbFfJAnnm), from the
manifest's `support`, else the built-in profile's. A mod's install help - the new optional manifest key `install_help`, else the built-in profile's (Unleashed carries bearstonem's text) - is
shown in its install-view row and its card's tooltip while it is not installed. `tools/install_view_smoke.py` now waits for each row's own result with its own timeout (`rows_show`)
instead of reading one row right after waiting for another.

**The cards show updates again (0.3.6).** The main window asked the servers only while the box "Check for updates when the launcher starts" was ticked, so a player who had
unticked it saw "Installed" on both cards while the install view said "Update available: 0.179.0 -> 0.180.0" and "0.3.24 -> 0.3.27 (pre-release)". The box is gone: the window
always asks quietly (the same question as the install view: the site with the installed version, GitHub's list of releases with pre-releases), at start, when another game folder is
chosen, and when it comes back to the front an hour or more after the last look. `check_updates_on_start` in an old `settings.json` is ignored and no longer written.

**Launch diagnostics (0.3.8).** A button on the bottom row runs D2R VR Headset Report (`D2R_VR_Headset_Report.exe`, which D2R VR Authentic's Setup puts beside `D2R.exe` since
0.192.22) for a headset picture that is doubled, cross-eyed or stretched, or hands at the waist. A question first says what to do: close the game, put the headset on, hold both
controllers in front, then OK. The launcher runs it with no window of its own (`--no-wait --out <Desktop>\D2R_VR_headset_report_<date>.txt --game <game folder>`, about 20 s,
stopped after 150 s), Play waits meanwhile, and when the report is written the line under the buttons names it and Explorer opens on it. No report program (an older Authentic),
a running game or a failure is one line under the buttons, never an error box. `--report-dir DIR` is the test aid that writes it elsewhere and opens no Explorer.

**Unread messages (0.3.9).** D2R VR Authentic's Settings (the only one that talks to the server) writes `[support] unread_replies=1` in the mod's `d2r_vr.ini`
(`mods\D2R-VR\d2rloader\plugins\`, else the old layout's `d2rloader\plugins\`) while a reply to the player's crash report is unread, and 0 once it has shown it.
The launcher only reads that flag (at start and with every 1.5 s poll; it never writes it, never asks a server): while it is set, Authentic's card says
"Unread messages - open Settings" in red and the big settings button blinks red when it is Authentic's. Clearing the flag stops it by itself.

## The window: `D2RVRLauncher.exe`

Plain Win32 and GDI+ (nothing to install; icon, pictures, manifest and version are in the exe). Built as the CMake target `d2rvrlauncher` on Windows.
It lists the D2RLoader mods of a game folder as cards (D2R VR Authentic and D2R VR Unleashed in the order they were installed on this computer - the older of the creation times of
`mods\<folder>` and its `modinfo.json`, so an update does not move a mod; mods that are not installed follow the installed ones; equal or unreadable times: Unleashed before Authentic;
then any other D2RLoader mod; `vrmodlauncher mods` prints the same order), starts the chosen one with the
OpenXR runtime picked for that start (never changing the system setting), and offers the mod's own settings (a big button after Play, named `settings_app.label` or "<mod name> Settings"),
Logs from the mod's manifest; **Uninstall** is a button on the card of each installed D2R VR mod (0.3.1: it runs the mod's own uninstaller after a question that names the mod, never while the game runs; Unleashed's without `/SILENT` so its own question shows; a copy with no uninstaller, e.g. from a ZIP, gets the words for removing it by hand; a D2RLoader mod the launcher does not know has no button; the launcher never deletes a mod folder). What it decides is in
`src/gui_model.*` (tested without a window in `tests/gui_model_test.cpp`); `src/gui_window.cpp` only shows it; `src/gui_main.cpp` is `--play` and `--install-run`.

**Installing and updating (0.3.0).** "Install / update mods..." opens the **install view** (`src/gui_install_view.cpp`, its decisions in `src/gui_install_model.*`): D2RLoader, D2R VR Authentic and D2R VR Unleashed, each
with what is installed, what is newest (asked on a worker thread: "checking..." never freezes the window), where it comes from and how it is proven, and a box that is ticked only when it is a real
install or update: a missing piece, or a mod with a *proven* newer release. A version that could not be read is never ticked (its button says Update), and a mod that is current - or newer than the newest release
the site names - is never offered anything (no downgrade, no "repair" tick: to put it in again, uninstall it first). **What is installed** is read, in this order, from the mod's own `vrmod-manifest.json`, from the
`version` text of a manifest that does not validate (a field this build does not know), from the version resource of the mod's own plugin (the DLL under `d2rloader\plugins` whose Comments say `mod-id=<id>`); else it is
unknown ([docs/MOD_MANIFEST.md](docs/MOD_MANIFEST.md)). **Each row has its own buttons** beside its Installed / Newest lines: *Install*, *Update* or a greyed *Up to date* (D2RLoader: *Install*, *Repair* when its files differ,
*Up to date*), which ticks only that piece and installs at once, and *Uninstall* on an installed D2R VR mod (the mod's own uninstaller, as the card's button; D2RLoader has none: it is shared by every mod).
*Install selected* (on only when something ticked is a real install or update) downloads, checks the hash and installs in turn (D2RLoader first; the two mods through their own Setups, which show their own wizards), with a bar, a step line and a log; *Cancel* stops at the next
safe point (a Setup wizard that is open is the player's to finish or close). A release without a published checksum (today Authentic's) is installed only after a question whose default is No. A card whose mod has a newer
release shows an amber "Update available: 0.167.0 -> 0.168.0" and an **Update** button (**Install** when the mod is not installed); the check is the install view's own question, one request per
source, silent on failure, made at every start, when another game folder is chosen and when a window left open comes back to the front an hour after the last look (since 0.3.6 there is no box to switch it off). On a first run with no VR mod the view is offered once; the launcher's own Setup offers it on its finish page. All of it, with the pictures
`docs/screens/install_view_100pct.png` (a fresh game), `install_view_installed_current_100pct.png`, `install_view_update_available_100pct.png`, `install_view_plugin_version_100pct.png`, `install_view_result_100pct.png` and
`launcher_update_badges_100pct.png`: [docs/INSTALL_PATH.md](docs/INSTALL_PATH.md), "The window".

```
D2RVRLauncher.exe [--game DIR] [--home DIR] [--select MOD_ID] [--dry-run]
D2RVRLauncher.exe --install-view [--install-tick loader,authentic,unleashed]    the window with the install view opened right away (the card's Install / Update ticks one piece)
D2RVRLauncher.exe --play [--dry-run] --game DIR     no window: do Play once, print the outcome, exit 0 or the refusal's code (10 game running, 11 not installed / no D2RLoader,
                                                    24 runtime, 25 not a game, 32 the game never started without mods); also written to <home>\logs\gui_last.txt
                                                    (--skip-first-start-check: start even with no Settings.json in Saved Games, what "Start anyway" does)
D2RVRLauncher.exe --screenshot FILE.png             render the window (with --install-view: the view) to a PNG and exit   (test aids: --dpi N, --size WxH, --no-search, --processes LIST,
                                                    --no-update-check, --shot-now)
# test aids that reach a web server: only with VRML_ALLOW_HTTP_HOST=127.0.0.1:PORT (a loopback test server), else exit 2
D2RVRLauncher.exe --install-run loader,authentic,unleashed --game DIR [--accept-unverified] [--pin-file F]     no window: what Install selected does; one line per piece, exit 0 or the first failure's code
```

The window stays open after a start unless "Close the launcher when the game starts" is ticked (remembered in settings.json). `python tools/ui_smoke.py <exe> <work folder>`
starts the exe against a fake game folder and drives it (screenshots at 96 to 192 dpi, dry runs, a real start of a stand-in mod, Enter, close-on-start); `python tools/install_view_smoke.py --exe <exe> --fake-setup <fake_setup.exe> --work <folder>`
does the same for the install view and the update badges against a local web server and stand-in Setups (no internet; `--fake-plugins <folder>` adds the stand-in plugin DLLs the build makes for the checks that read a version
from a plugin); screenshots: `docs/screens/`.
