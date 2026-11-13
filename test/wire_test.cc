// The contracts round-trip through nanopb at their declared limits.
#include <cstdio>
#include <cstring>
#include <pb_decode.h>
#include <pb_encode.h>
#include "system/contracts/contracts.pb.h"

static int fails = 0;
#define CHECK(c) do { if (!(c)) { std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); ++fails; } } while (0)

template <typename T>
static bool roundtrip(const pb_msgdesc_t* d, const T& in, T& out, size_t max) {
    uint8_t buf[8192];
    pb_ostream_t os = pb_ostream_from_buffer(buf, sizeof buf);
    if (!pb_encode(&os, d, &in)) return false;
    if (os.bytes_written > max) return false;
    pb_istream_t is = pb_istream_from_buffer(buf, os.bytes_written);
    out = T{};
    return pb_decode(&is, d, &out);
}

int main() {
    {   // EgoState
        system_contracts_EgoState a = system_contracts_EgoState_init_zero, b;
        a.run = 3; a.tick = 41; a.frame = 123456789ULL; a.sim_ns = 9876543210ULL;
        a.x = 1.5; a.y = -2.25; a.yaw_deg = 90.f; a.speed = 4.f; a.wall_ns = 1ULL << 62;
        CHECK(roundtrip(system_contracts_EgoState_fields, a, b, system_contracts_EgoState_size));
        CHECK(b.tick == 41 && b.frame == a.frame && b.sim_ns == a.sim_ns && b.x == 1.5 && b.wall_ns == a.wall_ns);
    }
    {   // Trajectory at its 80-point limit
        static system_contracts_Trajectory a = system_contracts_Trajectory_init_zero, b;
        a.stamp_ns = 5; a.sequence = 7; a.tick = 9;
        a.points_count = 80;
        for (int i = 0; i < 80; ++i) {
            a.points[i].x = i; a.points[i].velocity = 0.5 * i; a.points[i].time_from_start = 0.1 * (i + 1);
        }
        CHECK(sizeof(a.points) / sizeof(a.points[0]) == 80);
        CHECK(roundtrip(system_contracts_Trajectory_fields, a, b, system_contracts_Trajectory_size));
        CHECK(b.points_count == 80 && b.points[79].x == 79 && b.points[79].time_from_start == a.points[79].time_from_start);
    }
    {   // BehaviourCmd with full-length strings
        system_contracts_BehaviourCmd a = system_contracts_BehaviourCmd_init_zero, b;
        a.seq = 2; a.kind = system_contracts_BehaviourKind_BehaviourKind_STOP_AT; a.x = 10; a.y = 20;
        std::memset(a.source, 's', sizeof a.source - 1);
        std::memset(a.reason, 'r', sizeof a.reason - 1);
        CHECK(sizeof a.source == 16 && sizeof a.reason == 32);
        CHECK(roundtrip(system_contracts_BehaviourCmd_fields, a, b, system_contracts_BehaviourCmd_size));
        CHECK(b.kind == a.kind && b.x == 10 && std::strcmp(a.reason, b.reason) == 0);
        CHECK(system_contracts_BehaviourKind_BehaviourKind_KEEP == 0 &&
              system_contracts_BehaviourKind_BehaviourKind_CHANGE_RIGHT == 5);
    }
    {   // AckermannCmd
        system_contracts_AckermannCmd a = system_contracts_AckermannCmd_init_zero, b;
        a.run = 1; a.tick = 41; a.frame = 77; a.steer = -0.1f; a.accel = -2.f; a.path = 2;
        CHECK(roundtrip(system_contracts_AckermannCmd_fields, a, b, system_contracts_AckermannCmd_size));
        CHECK(b.tick == 41 && b.frame == 77 && b.path == 2 && b.steer == -0.1f);
    }
    std::printf(fails ? "wire_test: %d FAILED\n" : "wire_test: all contracts round-trip\n", fails);
    return fails ? 1 : 0;
}
