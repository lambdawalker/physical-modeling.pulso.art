# Pulso Art

Header-only C++20 models for percussion editors. A pose describes the instrument, camera and current strike. Each mesh generates the projected triangles and hit regions for that frame. The headers use only the standard library, so a caller can use them with a CPU canvas, bgfx or its own renderer.

## Gallery

These previews come from [the rendering example](examples/gallery.cpp) using the same models as the instruments.

| Foundry · [Cowbells](include/pulso/art/cowbells.hpp) | Madera · [Claves and blocks](include/pulso/art/blocks.hpp) |
| --- | --- |
| ![Cowbell contacted by a wooden mallet, with a microphone below the mouth](docs/cowbells.png) | ![Bored clave, wood block and temple block on a three-position rack](docs/blocks.png) |
| **Cuero · [Congas](include/pulso/art/congas.hpp)** | **Dueto · [Bongos and campana](include/pulso/art/bongos.hpp)** |
| ![Three congas with a hand striking the center head](docs/congas.png) | ![A pair of bongos beside the campana](docs/bongos.png) |

## Use a model in an editor

Add `Art/include` to the C++ search path. Include a single family or use `#include <pulso/art.hpp>` for all four. Each family has its own namespace under `pulso::art`.

```cpp
#include <pulso/art/congas.hpp>

pulso::art::congas::Pose pose;
pulso::art::congas::Mesh mesh;

void frame(float secondsAfterHit) {
    pose.count = 3;
    pose.selected = 1;
    auto& drum = pose.drums[pose.selected];
    drum.force = 0.85f;
    drum.time = secondsAfterHit;
    drum.pos = 0.65f;
    mesh.build(pose);
}
```

Keep a mesh per editor to reuse its vector capacity. Build it on the UI thread. The flat `mesh.triangles` array contains three vertices per face. Coordinates use a centered 604 × 376 logical viewport with positive y up. Each vertex carries a depth and a packed ABGR color. `mesh.articulation(firstVertex)` takes the first **vertex index** of a triangle. Microphones use IDs starting at 100.

For shared hit testing, add `Common/include`, include `<pm/ui/triangles.hpp>` and call `pm::ui::pick(mesh, x, y)` with centered logical coordinates. The optional `pm::ui::BgfxRenderer<Mesh>` accepts these same types.

| Namespace | How to configure a pose |
| --- | --- |
| `congas` | Set `count` from 1 to 7. Each drum has dimensions, shell color, skin, microphone, strike force, position and elapsed time in seconds. |
| `bongos` | Slots 0 and 1 are the two drums. Slot 2 is the campana. Use `lefty` to exchange the drums and `focus` to isolate `selected`. |
| `cowbells` | Leave `group` null for one bell. For a rack, supply an array of 1–13 poses and its actual `count`. Keep that array alive through the build. |
| `blocks` | Uses the same rack convention. Select a solid pair, bored clave, block, polymer block, temple block or slit drum with `kind` from 0 to 5. Supply the finish and striker colors directly. Madera resolves its material catalog in its own adapter. |

Call the rack family's `swing(pose, seconds, velocity, muted, choke)` for each struck part before building. [Rack geometry](include/pulso/art/rack.hpp) shares strike motion, tubing and hit regions. [Hand drum geometry](include/pulso/art/hand_drum.hpp) shares lighting, projection, fingers and palm motion. The instrument owns its parameter mapping, sound model and audio timing.

## Independent checkouts

In Pulso, edit the headers under `Art/include/pulso/art/`. The four adapters pick them up from the sibling `Art/` directory. An isolated checkout uses its own generated subset in `Source/vendor/pulso/art/`. Define `PULSO_BUNDLED_ART` to exercise that path inside the workspace. The models compile into the application or plug-in.

From `Art/`, use GNU Make, a C++20 compiler and Python 3.10 or later.

```sh
make test                              # Independent geometry and sync tests
make check                             # Compare all four snapshots without writing
python3 tools/sync.py --write Cuero    # Refresh only Cuero
make sync                              # Refresh all four snapshots
```

Run `make check` after refreshing. Include updated snapshots in the corresponding instrument commits for CI. The sync tool refuses to overwrite locally edited files. Use `--workspace PATH` to point it at a different directory of instrument checkouts.

## Recreate the gallery

The optional example uses the sibling Common library, existing bgfx objects and Cairo. On Linux with the matching development packages and an existing graphics build, run the following from `Art/`.

```sh
gfx=../Cuero/Source
make gallery CPPFLAGS="-isystem $gfx/vendor/bgfx/include" \
  BGFX_LIBS="$gfx/build/bgfx.o $gfx/build/bimg.o $gfx/build/bx.o -Wl,--gc-sections -lX11 -ldl -pthread" \
  RUNNER="xvfb-run -a"
```

Omit `RUNNER` on a desktop with a working display. The example writes the four PNG files under `docs/`. It builds no audio targets.

[MIT license](LICENSE)
