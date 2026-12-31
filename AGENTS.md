# Working on Brostein

Start with [README.md](README.md) and the requested client. Keep each change on a separate branch and describe the player-visible result in the pull request.

Check `git status -sb` before editing. Preserve existing work and confirm the intended base branch. For review-only requests, report findings with file references and leave files unchanged. Keep commits scoped to the task. Do not merge unless explicitly requested.

For large changes, check the latest shared base, related branches and open PRs for overlap. Identify which client and entry point are available. If work may exist only on another machine, state the gap and coordinate before duplicating it. See the [task examples](docs/Oppgaver.md).

## Brostein delivery

- When moving machines, read [Mac handoff](docs/Bytte-Mac.md) before installing developer tools. Record the exact artifact and commit tested. Recheck current branches and releases. Keep player data, local credentials and signing identities out of handoff files.
- Brostein is the player-facing name. Keep DRIV identifiers, paths, storage keys and protocols stable. Prioritize Unreal for graphics unless the request targets the browser. Website, accounts and admin belong in driv-allan.
- For stacked PRs inspect each base, head and diff. Verify the merged tree before retargeting the next PR. A queued job has no result. Separate runner capacity failures from failed tests and report local substitutes explicitly.
- Check the actual release asset before changing system requirements. Follow [Mac packaging](.agents/skills/brostein-mac/SKILL.md) for Finder tests and [Unreal comparisons](.agents/skills/brostein-unreal-check/SKILL.md) for graphics. Keep pilots separate from public downloads.
- For domain changes inspect ClaimUrl, HubInput.inl, Downloads/verify_site.py and ProfileScope in DrivCloud.cs. ProfileScope protects existing local identities. Preserve the original scope or test an explicit migration with synthetic profiles. Verify old clients can still link accounts.

## Route delivery on Mac

- Keep the standalone DMG small. Store route sources, catalog configuration and distributable data on GitHub. Use verified GitHub Releases objects and a versioned catalog. Upload and check every dependency before advancing the catalog. Keep a working local fallback and test offline replay.
- Offer only routes supported by the bundled engine. Data updates must never install executable code. Keep accounts, ride histories and secrets out of GitHub. Test new engine capabilities separately before distribution. See [compact builds](MacRide/Standalone/README.md#kompakt-pilot-med-rutekatalog-fra-github).

## Source layout

- Check the target Windows release against docs/Oppdatering4.md. The shipping UI is in `DRIV-UE-Kilde/Hub`. The older C# project in `DRIV-Start` supplies selected classes to the service.
- `DRIV-UE-Kilde/Build-Hub.ps1` and `Merge-Worlds.ps1` assemble the three Unreal modules from `DRIV-Beta`, `DRIV-Kongsveien` and `Solara`. The other worlds contain copies of some base classes. [Compare the three worlds](docs/Unreal-verdener.md) and check the merger when changing shared ride behaviour.
- `DRIV-UE-Kilde/Service/Build.ps1` extracts C# sections by exact source strings. Inspect the build script before renaming or reformatting these sections. Change source inputs and run the standalone tests. Generated staging files are disposable.
- `Web/DRIV-Nett.html` has separate browser logic and storage. A Windows change does not propagate to the web game.
- Keep the current standalone choices intact unless the task changes them. Guest rides are temporary. Profiles stay isolated. Road, gravel and time trial bikes are available from the start. The shop, chests and group rides are disabled in this build. Preserve existing saved progress.
- The live account service runs separately. Use simulated identities, temporary folders and loopback for tests. Keep credentials, device identifiers, player files, purchased assets and Unreal binaries out of the repository. Check for newly generated `SecurityToken` entries in Unreal configuration before staging changes.

## Web game handoff

- Maintain browser gameplay in `Web/` and 3D rendering in `Web/3d/`. Site routes, accounts, statistics and Supabase belong in [driv-allan](https://github.com/allandj98/driv-allan).
- Follow [Web/README.md](Web/README.md) to build and test a clean revision. Keep local prototypes out of deliveries. Record the commit and generated `GAME_VERSION`. A delivery uses the entire `Web/dist/` in a separate site PR under `public/driv/`.
- Coordinate changes to frame messages, diary keys and ride fields with the site. Test guest and synthetic profile flows, including reopening an existing diary. A game merge does not authorize publication.

## Verification

- See [developer setup](docs/Utvikling.md) for versions and installation. From the repository root, run `node scripts/check.mjs` with Node 26 and `python -m unittest discover -s DRIV-Beta/Bridge -p test_kickr.py` with Python 3.11 and 3.14. Report missing environments explicitly.
- For C++ changes, run `bash scripts/check-cpp.sh` if present or follow the standalone C++ instructions in the developer guide. These tests use a local Unreal header substitute. They do not verify a packaged game.
- For Windows changes follow [docs/Windows.md](docs/Windows.md). The standalone C# tests run without Unreal. Keep the external sensor bridge environment separate from Unreal Python.
- For web ride or storage changes, run the [Chrome journey](docs/Utvikling.md#nettlesertest) with `python Web/test_ride.py -v`. Verify any requested playable URL in a browser before reporting it as available.
- For UI changes include the client, route, viewport and manual watts. Distinguish simulated checks, physical trainer tests and multi-PC tests. A passing server test does not establish that a shipping client can join a live ride.
