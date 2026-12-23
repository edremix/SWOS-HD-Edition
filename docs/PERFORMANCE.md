# Enhanced Graphics performance and 720p

The 1.0.4 launcher adds a separate **Internal rendering** setting to
the normal launcher and RecompLauncher. The existing native game/runtime and HD
assets are retained from 1.0.3.

| Internal rendering | Render scale | Intended use |
|---|---|---|
| 720p — Performance | 1× | Recommended default for lower GPU load. |
| 1440p — Quality | 2× | Sharper rendering on a faster GPU. |
| 2160p — Ultra | 3× | The previous fixed rendering quality. |

The old launcher always selected 3× rendering on a 1280 × 720 base: 3840 × 2160
internally, even when the display window was smaller. Merely choosing a smaller
window did not change that render scale. The 720p setting reduces the nominal
render pixel count to one ninth of 2160p. This is not a measured ninefold FPS
improvement: CPU, texture, shader and presentation costs still apply.

## Recommended settings

1. Choose **Internal rendering → 720p — Performance**.
2. Leave **FXAA edge smoothing** off initially.
3. Optionally select **Display preset → 1280 × 720 (16:9)** for a smaller window.
   You can also keep a larger fullscreen output: internal rendering stays at 720p.
4. Keep Enhanced Graphics enabled if desired; the HD textures, menus, crests and
   player colours remain available with every internal rendering setting.

The 1.0.5 standalone launcher saves all six choices automatically when changed
and restores them when reopened. In RecompLauncher they are stored with the other settings. Existing
settings without a `render` entry use the new 720p default. Select 2160p to restore
the previous rendering quality.

Shader compilation remains synchronous because earlier SWOS tests found rendering
problems with asynchronous compilation. No game-speed or physics changes are
introduced. 21:9/32:9 preserve the existing pitch field of view and side bars.

## Manual option for the published 1.0.3 runtime

For an existing custom `swos.exe` shortcut or command line, replace all three
scale flags together:

```text
--resolution_scale=1 --draw_resolution_scale_x=1 --draw_resolution_scale_y=1
```

Optionally use `--window_width=1280 --window_height=720 --fullscreen=false`.
Retain the existing HD, data, input and save arguments. The 1.0.3 graphical
launcher still supplies its fixed 3× flags; it does not offer these new controls.

This release has no FPS guarantee or weak-hardware benchmark claim. Lower
internal resolution primarily helps when the GPU is the bottleneck.
