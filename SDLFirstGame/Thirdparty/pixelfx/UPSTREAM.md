# pixelfx vendored source

- Upstream: https://github.com/patch-gg/pixelfx
- Vendored commit: `5294518ce7c72e48b6100a744596e0acf57f2826`
- License: MIT (see `LICENSE`; third-party notices in `NOTICE.md`)

Only the runtime effect sources needed by this game are vendored:

- `src/core/` — effect runtime used by the export tool
- `src/fx/impacts/hit-spark.js` — hit spark effect
- `src/fx/spawn/poof.js` — death poof effect
- `tools/render.mjs`, `tools/lib/` — sprite-sheet exporter (Node.js only, not required at game runtime)

SDL2 does not embed a JavaScript engine, so runtime integration uses pixelfx's
official sprite-sheet export path. The PNG + JSON sheets committed under
`SDLFirstGame/resources/fx/` were generated with:

```bash
node SDLFirstGame/Thirdparty/pixelfx/tools/render.mjs impacts/hit-spark spawn/poof --sheet --out /tmp/pixelfx_render
```

Then `hit-spark.png/.json` and `poof.png/.json` were copied to
`SDLFirstGame/resources/fx/`. `ParticleMgr` loads those sheets with SDL2_image
and plays their frames for hit/death effects.
