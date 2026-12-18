// SPDX-License-Identifier: MIT
// Optional integration example. Render all families without any plug-in code.
#include <pulso/art.hpp>
#include <pm/ui/bgfx_renderer.hpp>
#include <cairo/cairo.h>
#include <cstdio>

using namespace pulso::art;

template<class Mesh, class Pose>
bool preview(const char* path, const Pose& pose) {
    constexpr int scale = 3;
    std::vector<std::uint32_t> pixels(W*H*scale*scale);
    pm::ui::BgfxRenderer<Mesh, W, H> renderer;
    renderer.open();
    const bool ok = renderer.draw(pose, pixels.data(), W*scale, H*scale);
    std::printf("%s via %s\n", path, renderer.backend);
    renderer.close();
    if (!ok || std::count_if(pixels.begin(), pixels.end(),
                             [](auto p){ return p != 0; }) < 5000) return false;

    auto texture = cairo_image_surface_create_for_data(
        reinterpret_cast<unsigned char*>(pixels.data()), CAIRO_FORMAT_ARGB32,
        W*scale, H*scale, W*scale*4);
    auto page = cairo_image_surface_create(CAIRO_FORMAT_RGB24, W, H);
    auto c = cairo_create(page);
    cairo_set_source_rgb(c, .084, .101, .12);
    cairo_paint(c);
    cairo_scale(c, 1./scale, 1./scale);
    cairo_set_source_surface(c, texture, 0, 0);
    cairo_pattern_set_filter(cairo_get_source(c), CAIRO_FILTER_BEST);
    cairo_paint(c);
    const bool saved = cairo_status(c) == CAIRO_STATUS_SUCCESS &&
                       cairo_surface_write_to_png(page, path) == CAIRO_STATUS_SUCCESS;
    cairo_destroy(c);
    cairo_surface_destroy(page);
    cairo_surface_destroy(texture);
    return saved;
}

int main() {
    cowbells::Pose bell;
    bell.metal = 2;
    bell.micDistance = 18;
    cowbells::swing(bell, .061f, .84f, false, false);
    if (!preview<cowbells::Mesh>("docs/cowbells.png", bell)) return 1;

    blocks::Pose rack, group[3];
    rack.group = group;
    rack.count = 3;
    rack.yaw = -.19f;
    rack.pitch = .48f;
    group[0].kind = 1;
    group[0].depth = .16f;
    group[0].thickness = 6;
    group[1].kind = 2;
    group[1].paint = 0xcf7533;
    group[2].kind = 4;
    group[2].paint = 0x925032;
    for (auto& part: group) {
        part.length = .87f;
        part.width = .54f;
        if (part.kind > 1) part.depth = .33f;
        blocks::swing(part, .079f, .72f, false, false);
    }
    if (!preview<blocks::Mesh>("docs/blocks.png", rack)) return 1;

    congas::Pose kit;
    kit.drums[0].r = .91f;
    kit.drums[0].rgb = 0xab572e;
    kit.drums[1].rgb = 0xdb9148;
    kit.drums[1].time = .05f;
    kit.drums[1].force = .89f;
    kit.drums[2].r = 1.07f;
    kit.drums[2].rgb = 0x934435;
    kit.selected = 1;
    kit.yaw = -.35f;
    kit.pitch = .68f;
    if (!preview<congas::Mesh>("docs/congas.png", kit)) return 1;

    bongos::Pose duo;
    duo.drums[0].r = .9f;
    duo.drums[1].r = 1.12f;
    for (auto& part: duo.drums) part.h = 2.05f;
    duo.drums[0].rgb = duo.drums[1].rgb = 0xb96331;
    duo.drums[1].time = .064f;
    duo.drums[1].force = .86f;
    duo.drums[1].left = true;
    duo.selected = 1;
    duo.yaw = -.18f;
    duo.pitch = .65f;
    duo.drums[2].rgb = 0x7f878c;
    duo.drums[2].r = .86f;
    duo.drums[2].pos = .89f;
    if (!preview<bongos::Mesh>("docs/bongos.png", duo)) return 1;

    scrapers::Pose guiro;
    guiro.zoom=1.14f;
    if (!preview<scrapers::Mesh>("docs/scrapers.png", guiro)) return 1;

    shakers::Pose semillas;
    semillas.zoom=1.25f;
    if (!preview<shakers::Mesh>("docs/shakers.png", semillas)) return 1;

    timbales::Pose chispa;
    chispa.hits[0]={.045f,.86f,.47f,.8f,0};
    chispa.hits[1]={.085f,.75f,.95f,.5f,4};
    if (!preview<timbales::Mesh>("docs/timbales.png", chispa)) return 1;
}
