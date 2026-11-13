// The contracts round-trip through nanopb at their declared limits.
#include <cstdio>
#include <string>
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
        a.x = 1.5; a.y = -2.25; a.heading = 1.5707963; a.steer = 0.2f; a.speed = 4.f; a.wall_ns = 1ULL << 62;
        CHECK(roundtrip(system_contracts_EgoState_fields, a, b, system_contracts_EgoState_size));
        CHECK(b.tick == 41 && b.frame == a.frame && b.sim_ns == a.sim_ns && b.x == 1.5 && b.heading == a.heading && b.steer == 0.2f && b.wall_ns == a.wall_ns);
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
    {   // PlanStatus with a full-length reason and signed fields
        system_contracts_PlanStatus a = system_contracts_PlanStatus_init_zero, b;
        a.stamp_ns = 5; a.sequence = 7; a.cmd = system_contracts_BehaviourKind_BehaviourKind_YIELD;
        a.state = system_contracts_PlanState_PlanState_PLAN_OCP_FALLBACK;
        a.limit = system_contracts_LimitKind_LimitKind_LIMIT_CROSSING;
        a.change = system_contracts_ChangeState_ChangeState_CHANGE_REFUSED_NO_LANE;
        a.lane = -3; a.yield_crossed = -1; a.change_target_lane = -1; a.lateral = -0.25f;
        std::memset(a.reason, 'r', sizeof a.reason - 1);
        CHECK(sizeof a.reason == 48);
        CHECK(roundtrip(system_contracts_PlanStatus_fields, a, b, system_contracts_PlanStatus_size));
        CHECK(b.lane == -3 && b.yield_crossed == -1 && b.change == a.change && b.state == a.state &&
              std::strcmp(a.reason, b.reason) == 0);
    }
    {   // Route at its 16-lane limit, ControlDiagnostics, ChangeState's appended values
        system_contracts_Route a = system_contracts_Route_init_zero, b;
        a.stamp_ns = 9; a.lanes_count = 16;
        for (int i = 0; i < 16; ++i) a.lanes[i] = -i;
        a.target_lane = -1; a.s_start = 12.5;
        CHECK(roundtrip(system_contracts_Route_fields, a, b, system_contracts_Route_size));
        CHECK(b.lanes_count == 16 && b.lanes[15] == -15 && b.target_lane == -1);
        system_contracts_ControlDiagnostics c = system_contracts_ControlDiagnostics_init_zero, d;
        c.tick = 3; c.lat_err = -0.1f; c.stale = 2; c.target_x = 100.25;
        CHECK(roundtrip(system_contracts_ControlDiagnostics_fields, c, d, system_contracts_ControlDiagnostics_size));
        CHECK(d.tick == 3 && d.stale == 2 && d.target_x == 100.25);
        CHECK(system_contracts_ChangeState_ChangeState_CHANGE_ABORT_BLOCKED == 6);
    }
    {   // RouteCmd at its limits (G3), TrafficControlSet at its limits (G1), PASS_OPPOSITE (G5)
        static system_contracts_RouteCmd a = system_contracts_RouteCmd_init_zero, b;
        a.stamp_ns = 7; a.seq = 2; a.wx_count = 64; a.wy_count = 64; a.turns_count = 32;
        for (int i = 0; i < 64; ++i) { a.wx[i] = 1.5 * i; a.wy[i] = -2.25 * i; }
        for (int i = 0; i < 32; ++i) a.turns[i] = static_cast<system_contracts_RouteTurn>(i % 3);
        std::snprintf(a.source, sizeof a.source, "%s", "acc.scenario.xx");   // 15 chars + NUL
        CHECK(roundtrip(system_contracts_RouteCmd_fields, a, b, system_contracts_RouteCmd_size));
        CHECK(b.wx_count == 64 && b.wy[63] == -2.25 * 63 && b.turns_count == 32 &&
              b.turns[31] == system_contracts_RouteTurn_RouteTurn_TURN_LEFT &&
              std::string(b.source) == "acc.scenario.xx");
        static system_contracts_TrafficControlSet c = system_contracts_TrafficControlSet_init_zero, d;
        c.stamp_ns = 11; c.frame = 12345; c.run = 1; c.tick = 99; c.controls_count = 32;
        for (int k = 0; k < 32; ++k) {
            auto& t = c.controls[k];
            t.id = 1000 + k; t.kind = system_contracts_ControlKind_ControlKind_CTRL_STOP_SIGN;
            t.state = system_contracts_LightState_LightState_LIGHT_RED; t.time_in_state = 3.5f;
            t.remaining_s = -1.0f; t.distance = 10.0f * k; t.affects_ego = (k == 0);
            t.stop_x_count = t.stop_y_count = t.stop_road_count = t.stop_lane_count = 8;
            for (int i = 0; i < 8; ++i) { t.stop_x[i] = 100.0 + i; t.stop_y[i] = -50.0 - i;
                                          t.stop_road[i] = 40 + i; t.stop_lane[i] = -1 - i; }
        }
        CHECK(roundtrip(system_contracts_TrafficControlSet_fields, c, d, system_contracts_TrafficControlSet_size));
        CHECK(d.controls_count == 32 && d.tick == 99 && d.controls[31].id == 1031 &&
              d.controls[31].stop_lane[7] == -8 && d.controls[0].affects_ego &&
              d.controls[5].remaining_s == -1.0f && d.controls[5].stop_y[7] == -57.0);
        CHECK(system_contracts_BehaviourKind_BehaviourKind_PASS_OPPOSITE == 6);
    }
    std::printf(fails ? "wire_test: %d FAILED\n" : "wire_test: all contracts round-trip\n", fails);
    return fails ? 1 : 0;
}
