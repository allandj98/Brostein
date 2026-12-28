# Working on DRIV

Start with [README.md](README.md) and the requested client. Keep each change on a separate branch and describe the player-visible result in the pull request.

Check `git status -sb` before editing. Preserve existing work and confirm the intended base branch. For review-only requests, report findings with file references and leave files unchanged. Keep commits scoped to the task. Do not merge unless explicitly requested.

## Source layout

- The Windows 0.2.3 client ships in standalone mode. The shipping UI is in `DRIV-UE-Kilde/Hub`. The older C# project in `DRIV-Start` supplies selected classes to the service.
- `DRIV-UE-Kilde/Build-Hub.ps1` and `Merge-Worlds.ps1` assemble the three Unreal modules from `DRIV-Beta`, `DRIV-Kongsveien` and `Solara`. The other worlds contain copies of some base classes. Check the relevant copies and the merger when changing shared ride behaviour.
- `DRIV-UE-Kilde/Service/Build.ps1` extracts C# sections by exact source strings. Inspect the build script before renaming or reformatting these sections. Change source inputs and run the standalone tests. Generated staging files are disposable.
- `Web/DRIV-Nett.html` has separate browser logic and storage. A Windows change does not propagate to the web game.
- Keep the current standalone choices intact unless the task changes them. Guest rides are temporary. Profiles stay isolated. Road, gravel and time trial bikes are available from the start. The shop, chests and group rides are disabled in this build. Preserve existing saved progress.
- The live account service runs separately. Use simulated identities, temporary folders and loopback for tests. Keep credentials, device identifiers, player files, purchased assets and Unreal binaries out of the repository. Check for newly generated `SecurityToken` entries in Unreal configuration before staging changes.

## Verification

- See [developer setup](docs/Utvikling.md) for versions and installation. From the repository root, run `node scripts/check.mjs` with Node 24 and 26 and `python -m unittest discover -s DRIV-Beta/Bridge -p test_kickr.py` with Python 3.11 and 3.14. Report missing environments explicitly.
- For C++ changes, run `bash scripts/check-cpp.sh` if present or follow the standalone C++ instructions in the developer guide. These tests use a local Unreal header substitute. They do not verify a packaged game.
- For Windows changes follow [docs/Windows.md](docs/Windows.md). The standalone C# tests run without Unreal. Keep the external sensor bridge environment separate from Unreal Python.
- For UI changes include the client, route, viewport and manual watts. Distinguish simulated checks, physical trainer tests and multi-PC tests. A passing server test does not establish that a shipping client can join a live ride.
