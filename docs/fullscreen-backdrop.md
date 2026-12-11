# Title, loading and server-select art (HD backdrop)

The start-up title screen and the map loading screen can show our own
full-window art instead of the legacy Webzen pictures. The art stays sharp
and undistorted in any window: 4:3, 16:9, 16:10, 21:9, windowed or 4K.

## How it is shown

- The art is one **21:9 (7:3)** picture shipped in four sizes. The client picks the
  smallest size that fills the window without upscaling, so common windows
  (1280×720, 1920×1080, 2560×1440, 3840×2160) get it pixel for pixel; 3440×1440 is scaled by about 2%.
- The picture fills the whole window from its center. Wider or narrower windows
  crop the edges: no stretching and no black bars. **Keep important content in
  the central 4:3 area** (for example 1440×1080 of the 2520×1080 size).
- If no complete set is present, the client falls back to the legacy pictures.

## Files

Put the files in `Data\Interface\`. A size is cut into 1024×1024 tiles, numbered
left to right, top to bottom, from `01`:

| Size | Tiles (columns × rows) | Title screen | Loading screen |
|---|---|---|---|
| 1680×720 | 2 × 1 | `eq_title_720_01..02.OZJ` | `eq_loading_720_01..02.OZJ` |
| 2520×1080 | 3 × 2 | `eq_title_1080_01..06.OZJ` | `eq_loading_1080_01..06.OZJ` |
| 3360×1440 | 4 × 2 | `eq_title_1440_01..08.OZJ` | `eq_loading_1440_01..08.OZJ` |
| 5040×2160 | 5 × 3 | `eq_title_2160_01..15.OZJ` | `eq_loading_2160_01..15.OZJ` |

The last column and row are narrower or shorter (the remainder of the size).
An OZJ file is a JPEG with 24 bytes in front; copy those 24 bytes from any
existing client OZJ. Any subset of sizes works; missing sizes are skipped.

## Loading screen: random picture per session

Several loading pictures can ship side by side as `eq_loading_1`, `eq_loading_2`,
`eq_loading_3` (files `eq_loading_<N>_<height>_NN.OZJ`, same sizes and tiles as
above). The client picks one at random when it starts and shows it on every map
loading of that session. A missing variant falls through to the next one, then
to the single picture `eq_loading_<height>_NN.OZJ`, then to the legacy art.

## Server-select screen: animated 2D picture

With `eq_server_<height>_NN.OZJ` present (same sizes and tiles as above) the
server-select/login screen shows this picture instead of the 3D login map. The
animation is drawn by the client on top of the still picture, no video:

| File | What it is | Effect |
|---|---|---|
| `eq_server_glow.OZJ` | 1024×512 grey mask of the turquoise details | breathes twice per 10 s loop |
| `eq_server_sky_1..3.OZJ` | 1024×512 grey masks of cloud areas (left, right, center) | short double flashes inside the clouds, no visible bolts |

A mask covers the whole 7:3 picture (it is stretched over it, so 1024×512 is fine);
white = full light, black = none; keep it soft (blurred). Missing masks are
skipped. Timings and colours are constants in `ServerSelectBackdrop.cpp`.
