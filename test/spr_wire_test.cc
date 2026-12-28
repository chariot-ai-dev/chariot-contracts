// The SPR schema (system.spr) round-trips through nanopb at its declared limits: the frame header with every
// repeated field full, and the range set at its 128-observation cap. Wire limits only; what a consumer accepts
// is chariot-spatial's business (its VT-02 fixtures).
#include <cstdio>
#include <cstring>
#include <pb_decode.h>
#include <pb_encode.h>
#include "system/spr/spr.pb.h"

static int fails = 0;
#define CHECK(c) do { if (!(c)) { std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); ++fails; } } while (0)

template <typename T>
static bool roundtrip(const pb_msgdesc_t* d, const T& in, T& out, size_t max, size_t* written = nullptr) {
    static uint8_t buf[SYSTEM_SPR_SPR_PB_H_MAX_SIZE];
    pb_ostream_t os = pb_ostream_from_buffer(buf, sizeof buf);
    if (!pb_encode(&os, d, &in)) return false;
    if (written) *written = os.bytes_written;
    if (os.bytes_written > max) return false;
    pb_istream_t is = pb_istream_from_buffer(buf, os.bytes_written);
    std::memset(&out, 0, sizeof out);
    return pb_decode(&is, d, &out);
}

int main() {
    {   // SprFrameHeader with every repeated field at its cap and the largest values
        static system_spr_SprFrameHeader a = system_spr_SprFrameHeader_init_zero, b;
        a.version = 0xFFFFFFFFu; a.seq = ~0ULL; a.stamp_ns = ~0ULL; a.pub_ns = ~0ULL; a.capture_wall_ns = ~0ULL;
        a.source = _system_spr_SprSource_MAX; a.profile = _system_spr_SprProfile_MAX;
        a.has_grid = true; a.grid.resolution_m = 0.4f; a.grid.width = 200; a.grid.height = 200;
        a.grid.origin_x_m = -40.f; a.grid.origin_y_m = 40.f;
        a.layers_count = 16;
        for (int i = 0; i < 16; ++i) {
            auto& l = a.layers[i];
            l.layer = _system_spr_SprLayer_MAX; l.dtype = _system_spr_SprDtype_MAX; l.scale = 1e-3f; l.offset = -1.f;
            l.unknown = -2147483647 - 1; l.offset_bytes = 0xFFFFFFFFu; l.size_bytes = 0xFFFFFFFFu;
        }
        a.chunk_bytes = 0xFFFFFFFFu; a.n_objects = 32; a.n_movers = 32;
        a.movers_count = 32; a.objects_count = 32; a.boundaries_count = 16;
        for (int i = 0; i < 32; ++i) {
            a.movers[i].id = 0xFFFFFFFFu - i; a.movers[i].cls = _system_spr_SprClass_MAX; a.movers[i].x = -1e6f;
            a.movers[i].var_yaw = 1e-9f;
            a.objects[i].id = i; a.objects[i].class_conf = 255; a.objects[i].exist_conf = 255;
            a.objects[i].source = _system_spr_SprObjectSource_MAX; a.objects[i].height = 3.5f;
        }
        for (int i = 0; i < 16; ++i) { a.boundaries[i].id = i; a.boundaries[i].height_m = 0.15f; a.boundaries[i].has_line = true; }
        size_t n = 0;
        CHECK(sizeof(a.layers) / sizeof(a.layers[0]) == 16 && sizeof(a.movers) / sizeof(a.movers[0]) == 32 &&
              sizeof(a.objects) / sizeof(a.objects[0]) == 32 && sizeof(a.boundaries) / sizeof(a.boundaries[0]) == 16);
        CHECK(roundtrip(system_spr_SprFrameHeader_fields, a, b, system_spr_SprFrameHeader_size, &n));
        std::printf("SprFrameHeader full: %zu of %d bytes\n", n, (int)system_spr_SprFrameHeader_size);
        CHECK(b.seq == a.seq && b.capture_wall_ns == a.capture_wall_ns && b.has_grid && b.grid.width == 200 &&
              b.grid.origin_x_m == -40.f && b.layers_count == 16 && b.layers[15].unknown == a.layers[15].unknown &&
              b.layers[15].offset_bytes == 0xFFFFFFFFu && b.movers_count == 32 && b.movers[31].id == a.movers[31].id &&
              b.objects_count == 32 && b.objects[31].exist_conf == 255 && b.boundaries_count == 16 &&
              b.boundaries[15].height_m == 0.15f && b.source == a.source && b.profile == a.profile);
    }
    {   // one more than a cap does not encode into a valid header: nanopb refuses an over-full count
        static system_spr_SprFrameHeader a = system_spr_SprFrameHeader_init_zero;
        a.layers_count = 17;
        static uint8_t buf[system_spr_SprFrameHeader_size + 64];
        pb_ostream_t os = pb_ostream_from_buffer(buf, sizeof buf);
        CHECK(!pb_encode(&os, system_spr_SprFrameHeader_fields, &a));
    }
    {   // SprRangeSet at its 128-observation cap
        static system_spr_SprRangeSet a = system_spr_SprRangeSet_init_zero, b;
        a.frame = 7; a.stamp_ns = 1ULL << 62; a.wall_ns = 1ULL << 61; a.spr_seq = 99; a.obs_count = 128;
        for (int i = 0; i < 128; ++i) {
            auto& o = a.obs[i];
            o.source = _system_spr_SprRangeSource_MAX; o.sensor = i; o.object_id = 1000 + i; o.range_m = 0.5f * (i + 1);
            o.sector = _system_spr_SprRangeSector_MAX; o.pair_dt_us = -2000000; o.confidence = 255; o.filled = 0xFFFFFFFFu;
        }
        CHECK(sizeof(a.obs) / sizeof(a.obs[0]) == 128);
        CHECK(roundtrip(system_spr_SprRangeSet_fields, a, b, system_spr_SprRangeSet_size));
        CHECK(b.obs_count == 128 && b.obs[127].object_id == 1127 && b.obs[127].range_m == 64.f &&
              b.obs[127].pair_dt_us == -2000000 && b.spr_seq == 99 && b.stamp_ns == a.stamp_ns);
    }
    {   // the enum values the contract fixes (wire values must not move)
        CHECK(system_spr_SprProfile_SprProfile_PROFILE_UNSET == 0 && system_spr_SprProfile_SprProfile_WC == 1 && system_spr_SprProfile_SprProfile_ROAD == 2);
        CHECK(system_spr_SprSource_SprSource_PERCEPTION == 0 && system_spr_SprSource_SprSource_SIM_TRUTH == 1 && system_spr_SprSource_SprSource_REPLAY == 2);
    }
    std::printf(fails ? "spr_wire_test: %d FAIL\n" : "spr_wire_test: PASS\n", fails);
    return fails ? 1 : 0;
}
