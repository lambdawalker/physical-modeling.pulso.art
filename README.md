# Pulso Art

[Open the Art guide](https://lambdawalker.github.io/physical-modeling.pulso.art/) · [All Pulso instruments](https://lambdawalker.github.io/physical-modeling.pulso/)

Header-only C++20 models for percussion editors. A pose describes the instrument, camera and current strike. Each mesh generates the projected triangles and hit regions for that frame. The headers use only the standard library, so a caller can use them with a CPU canvas, bgfx or its own renderer.

[Microphone directivity](#microphone-directivity) · [Compare the seven instruments](https://github.com/lambdawalker/physical-modeling.pulso/blob/main/docs/instruments.md) · [Model + I/O](https://github.com/lambdawalker/physical-modeling.pulso.common/blob/main/docs/Modeling.md)

## Gallery

These previews come from [the rendering example](examples/gallery.cpp) using the same models as the instruments.

| Foundry · [Cowbells](include/pulso/art/cowbells.hpp) | Madera · [Claves and blocks](include/pulso/art/blocks.hpp) |
| --- | --- |
| ![Cowbell contacted by a wooden mallet, with a microphone below the mouth](docs/cowbells.png) | ![Bored clave, wood block and temple block on a three-position rack](docs/blocks.png) |
| **Cuero · [Congas](include/pulso/art/congas.hpp)** | **Dueto · [Bongos and campana](include/pulso/art/bongos.hpp)** |
| ![Three congas with a hand striking the center head](docs/congas.png) | ![A pair of bongos beside the campana](docs/bongos.png) |

**Surco · [Güiros and scrapers](include/pulso/art/scrapers.hpp)**

![Ridged gourd with a wooden scraper](docs/scrapers.png)

**Semilla · [Maracas and shakers](include/pulso/art/shakers.hpp)**

![Painted maracas with turned wooden handles](docs/shakers.png)

**Chispa · [Timbales](include/pulso/art/timbales.hpp)**

![Paired timbales with a head strike and a shell stroke](docs/timbales.png)

## Use a model in an editor

Add `Art/include` to the C++ search path. Include a single family or use `#include <pulso/art.hpp>` for all seven. Each family has its own namespace under `pulso::art`.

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
| `scrapers` | [Güiros, güiras and reco-recos](include/pulso/art/scrapers.hpp) with seven forms. Choose ridges, tines and springs. Drive position, angle and contact from 0 to 1. IDs 0, 1 and 2 select ridges, rim and tool. For Gourd and Slim, enable `surface` and supply signed `side` and `lean` (−1 to 1), per-tip loads and up to 24 path points. Pick the closest triangle before `bodyEnd` and pass its first index and barycentric coordinates to `locate`. Use `project` for the reverse map. |
| `shakers` | [Handheld shakers](include/pulso/art/shakers.hpp) with nine shapes, independent motion and orbit. Set each hand’s form, finish, size, age, strength and span in seconds. IDs 0 and 8 play the body. Add 1 for the net or base, 5 for the handle or cap. |
| `timbales` | [Paired steel shells](include/pulso/art/timbales.hpp) with orbit, zoom, stick rebound and membrane motion. Set radius, depth and the two impacts. Set `threeD=false` for the flat player view. Hit offsets 0–5 address open, center, edge, rimshot, shell and hoop in blocks of eight. |

Call the rack family's `swing(pose, seconds, velocity, muted, choke)` for each struck part before building. [Rack geometry](include/pulso/art/rack.hpp) shares strike motion, tubing and hit regions. [Hand drum geometry](include/pulso/art/hand_drum.hpp) shares lighting, projection, fingers and palm motion. The instrument owns its parameter mapping, sound model and audio timing.

## Independent checkouts

All seven instruments pin this repository at `Source/vendor/pulso/art`. Run `git submodule update --init --recursive` in an instrument checkout. Both renderers include the same model through `Source/Art.hpp`. The code compiles into the plug-in and app. No runtime asset downloads are needed.

Run `make test check` here with a C++20 compiler and GNU Make to exercise all seven families and verify that each header compiles on its own. Publish tested changes to this repository first. In each instrument that should adopt a change, fetch the Art submodule, check out the chosen commit, test the instrument and commit the updated Git link. Other instruments stay at their existing revisions.

## Recreate the gallery

The optional example uses the sibling Common library, existing bgfx objects and Cairo. On Linux with the matching development packages and an existing graphics build, run the following from `Art/`.

```sh
gfx=../Cuero/Source
make gallery CPPFLAGS="-isystem $gfx/vendor/bgfx/include" \
  BGFX_LIBS="$gfx/build/bgfx.o $gfx/build/bimg.o $gfx/build/bx.o -Wl,--gc-sections -lX11 -ldl -pthread" \
  RUNNER="xvfb-run -a"
```

Omit `RUNNER` on a desktop with a working display. The example writes the seven PNG files under `docs/`. It builds no audio targets.

[MIT license](LICENSE)

## Microphone directivity

In any of the seven instruments, open **Model + I/O → Outputs** and enable **Pickup 3D**. Apply **Live stage** to see both microphones, then choose Mic B in **Mic + FX → Mics**. Set Figure 8 and orbit the camera. The two lobes stay aligned with the capsule. Change its azimuth to move the pickup itself. Turning the camera alone leaves the sound unchanged.

| `PickupPose.pattern` | Shape | What to check |
| --- | --- | --- |
| 0 | Hidden | The capsule can stay visible while its overlay is off. |
| 1 | Omni | Uniform radius in every direction. Classic A uses this visual reference. |
| 2 | Cardioid | A front lobe with a rear null. |
| 3 | Supercardioid | A narrower front lobe and a small reversed rear lobe. |
| 4 | Figure 8 | Two equal lobes of opposite polarity and a null at the sides. |

**Read the colors.** Amber identifies A, teal identifies B and lavender marks a region of reversed polarity. Radius represents relative amplitude. It cannot predict room reflections, blockage or an absolute recording level.

### Renderer contract

[`pickupLobe`](include/pulso/art/geometry.hpp) evaluates `1 − k + k cos(θ)` from the capsule front (`−axis`). The coefficients are 0, 0.5, 0.63 and 1 for the four visible patterns. Use the magnitude for radius and the sign for color. The Common [panel](https://github.com/lambdawalker/physical-modeling.pulso.common/blob/main/include/pm/ui/studio.hpp) maps a disabled visualization or an inactive B pattern to zero. Art draws the pose. The instrument and Common calculate the sound.

Render triangles with alpha 48 in a second blended pass with depth testing, without writing depth or updating the picking buffer. The remaining mesh stays opaque. The Common CPU and bgfx renderers implement both passes.

Run `make test check` from the Art root. The [model tests](tests/models.cpp) exercise both capsules and the four patterns. In a running editor, also drag the execution point through a visible lobe. The surface must remain selectable and the variation area must follow the surface. Check this in both a bgfx instrument such as Cuero and a CPU-rendered instrument such as Chispa.

## Version tags

Run [Tag Pulso Art](.github/workflows/tag-library.yml) from main. Supply a stable tag such as `v1.2.0` and the full commit ID. The workflow tests that exact revision, checks that it belongs to main, then creates an annotated Git tag. Repeating the request for the same commit is safe. A conflicting tag fails.

For commits with a `VERSION` file, use `v` followed by the version in that file. The first two tags are reserved for the commits already used in released instruments.

| Tag | Commit |
| --- | --- |
| v1.0.0 | 5c77963632bfb932cb47a46a8427b4f267616af8 |
| v1.1.0 | bf2be3533700ec0c02fe5fc92a7d1429d90b154c |

Tag each revision once. Use a patch for fixes, a minor version for compatible additions and a major version for breaking changes. Each instrument chooses its own adoption date. The Pulso dependency workflow proposes updates through pull requests.
