// The connector's schema (system.mavlink) on the wire. The golden bytes were encoded by protoc from the
// prototype's schema (tools/gen_mavlink_golden.py): what nanopb writes here has to equal them, and what the
// prototype wrote has to decode here. The enum values and the nanopb limits are fixed below.
#include <cstdio>
#include <cstring>
#include <string>
#include <pb_decode.h>
#include <pb_encode.h>
#include "mavlink_golden.hh"
#include "mavlink_golden_2.hh"
#include "system/mavlink/mavlink.pb.h"

static int fails = 0;
#define CHECK(c) do { if (!(c)) { std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); ++fails; } } while (0)

template <size_t N>
static void set(char (&dst)[N], const std::string& s) {
    CHECK(s.size() == N - 1);   // the golden strings are full
    std::snprintf(dst, N, "%s", s.c_str());
}

// Encode `in`, compare with the golden bytes, decode the golden bytes into `out`, and encode that again.
template <typename T, size_t N>
static void golden(const char* name, const pb_msgdesc_t* d, const T& in, T& out, const uint8_t (&want)[N], size_t max) {
    uint8_t buf[SYSTEM_MAVLINK_MAVLINK_PB_H_MAX_SIZE];
    auto same = [&](const T& m) {
        pb_ostream_t os = pb_ostream_from_buffer(buf, sizeof buf);
        return pb_encode(&os, d, &m) && os.bytes_written == N && N <= max && std::memcmp(buf, want, N) == 0;
    };
    const int before = fails;
    CHECK(same(in));
    pb_istream_t is = pb_istream_from_buffer(want, N);
    std::memset(&out, 0, sizeof out);
    CHECK(pb_decode(&is, d, &out));
    CHECK(same(out));
    std::printf("%s %s: %zu bytes\n", fails == before ? "ok  " : "FAIL", name, N);
}

#define VALUE(e, v, n) static_assert(system_mavlink_##e##_##e##_##v == n, #v)
#define COUNT(e, n) static_assert(_system_mavlink_##e##_ARRAYSIZE == n, #e " has a new value: add it here")
VALUE(MavLinkState, MAV_LINK_DOWN, 0);
VALUE(MavLinkState, MAV_LINK_SYNC, 1);
VALUE(MavLinkState, MAV_LINK_UP, 2);
VALUE(MavLinkState, MAV_LINK_STALE, 3);
COUNT(MavLinkState, 4);
VALUE(MavDriveState, MAV_DRIVE_IDLE, 0);
VALUE(MavDriveState, MAV_DRIVE_ENGAGING, 1);
VALUE(MavDriveState, MAV_DRIVE_ACTIVE, 2);
VALUE(MavDriveState, MAV_DRIVE_ZEROING, 3);
VALUE(MavDriveState, MAV_DRIVE_YIELDED, 4);
VALUE(MavDriveState, MAV_DRIVE_ESTOP, 5);
COUNT(MavDriveState, 6);
VALUE(MavEventKind, MAV_EV_LINK_SYNC, 0);
VALUE(MavEventKind, MAV_EV_LINK_UP, 1);
VALUE(MavEventKind, MAV_EV_LINK_STALE, 2);
VALUE(MavEventKind, MAV_EV_LINK_DOWN, 3);
VALUE(MavEventKind, MAV_EV_MODE, 4);
VALUE(MavEventKind, MAV_EV_ARMED, 5);
VALUE(MavEventKind, MAV_EV_DISARMED, 6);
VALUE(MavEventKind, MAV_EV_ENGAGED, 7);
VALUE(MavEventKind, MAV_EV_CMD_STALE, 8);
VALUE(MavEventKind, MAV_EV_CMD_HOLD, 9);
VALUE(MavEventKind, MAV_EV_YIELD_MODE, 10);
VALUE(MavEventKind, MAV_EV_YIELD_DISARMED, 11);
VALUE(MavEventKind, MAV_EV_YIELD_STICKS, 12);
VALUE(MavEventKind, MAV_EV_ESTOP, 13);
VALUE(MavEventKind, MAV_EV_RELEASED, 14);
VALUE(MavEventKind, MAV_EV_ACK, 15);
VALUE(MavEventKind, MAV_EV_ACK_TIMEOUT, 16);
VALUE(MavEventKind, MAV_EV_STATUSTEXT, 17);
VALUE(MavEventKind, MAV_EV_CLAMPED, 18);
VALUE(MavEventKind, MAV_EV_DATA_STALE, 19);
VALUE(MavEventKind, MAV_EV_ENGAGE_FAILED, 20);
VALUE(MavEventKind, MAV_EV_REPLY, 21);
VALUE(MavEventKind, MAV_EV_WITHDRAWN, 22);
VALUE(MavEventKind, MAV_EV_CONDITION_LOST, 23);
VALUE(MavEventKind, MAV_EV_CMD_REFUSED, 24);
VALUE(MavEventKind, MAV_EV_RELEASE_NEEDED, 25);
COUNT(MavEventKind, 26);
VALUE(MavBrake, MAV_BRAKE_UNKNOWN, 0);
VALUE(MavBrake, MAV_BRAKE_SET, 1);
VALUE(MavBrake, MAV_BRAKE_RELEASED, 2);
COUNT(MavBrake, 3);
VALUE(MavRequestKind, MAV_REQ_STATUS, 0);
VALUE(MavRequestKind, MAV_REQ_SET_MODE, 1);
VALUE(MavRequestKind, MAV_REQ_ARM, 2);
VALUE(MavRequestKind, MAV_REQ_DISARM, 3);
VALUE(MavRequestKind, MAV_REQ_ENGAGE, 4);
VALUE(MavRequestKind, MAV_REQ_DISENGAGE, 5);
VALUE(MavRequestKind, MAV_REQ_ESTOP, 6);
VALUE(MavRequestKind, MAV_REQ_RELEASE, 7);
COUNT(MavRequestKind, 8);
VALUE(MavRefuse, MAV_OK, 0);
VALUE(MavRefuse, MAV_REFUSE_LINK, 1);
VALUE(MavRefuse, MAV_REFUSE_MODE, 2);
VALUE(MavRefuse, MAV_REFUSE_NOT_ARMED, 3);
VALUE(MavRefuse, MAV_REFUSE_EKF, 4);
VALUE(MavRefuse, MAV_REFUSE_FAILSAFE, 5);
VALUE(MavRefuse, MAV_REFUSE_CMD_NOT_ZERO, 6);
VALUE(MavRefuse, MAV_REFUSE_STICKS, 7);
VALUE(MavRefuse, MAV_REFUSE_ESTOP, 8);
VALUE(MavRefuse, MAV_REFUSE_BUSY, 9);
VALUE(MavRefuse, MAV_REFUSE_UNKNOWN_REQUEST, 10);
VALUE(MavRefuse, MAV_REFUSE_STALE_DATA, 11);
VALUE(MavRefuse, MAV_REFUSE_CONFIG, 12);
VALUE(MavRefuse, MAV_REFUSE_STOPPING, 13);
VALUE(MavRefuse, MAV_REFUSE_TOO_SOON, 14);
COUNT(MavRefuse, 15);
VALUE(MavCmdRefuse, MAV_CMD_OK, 0);
VALUE(MavCmdRefuse, MAV_CMD_UNDATED, 1);
VALUE(MavCmdRefuse, MAV_CMD_EXPIRED, 2);
VALUE(MavCmdRefuse, MAV_CMD_FUTURE, 3);
VALUE(MavCmdRefuse, MAV_CMD_ORDER, 4);
VALUE(MavCmdRefuse, MAV_CMD_INVALID, 5);
VALUE(MavCmdRefuse, MAV_CMD_UNSUPPORTED, 6);
VALUE(MavCmdRefuse, MAV_CMD_OTHER_FEED, 7);
VALUE(MavCmdRefuse, MAV_CMD_DISABLED, 8);
COUNT(MavCmdRefuse, 9);

int main() {
    {
        system_mavlink_MavDriveCmd a = system_mavlink_MavDriveCmd_init_zero, b;
        a.ts_ms = 1234567890123; a.v = 0.75f; a.omega = -0.5f; a.seq = 4000000001u;
        golden("MavDriveCmd", system_mavlink_MavDriveCmd_fields, a, b, kGoldenMavDriveCmd, system_mavlink_MavDriveCmd_size);
        CHECK(b.v == 0.75f && b.omega == -0.5f && b.seq == 4000000001u);
    }
    {
        system_mavlink_MavState a = system_mavlink_MavState_init_zero, b;
        a.ts_ms = 1234567890124; a.boot_ms = 4000000002u;
        a.link = system_mavlink_MavLinkState_MavLinkState_MAV_LINK_STALE; a.mode = 15;
        set(a.mode_name, "mode_name_15chr"); a.armed = true; a.system_status = 4;
        a.ekf_flags = 831; a.ekf_position_ok = true; a.ekf_vel_var = 0.125f; a.ekf_pos_var = 0.25f;
        a.roll = 0.5f; a.pitch = -0.75f; a.yaw = 1.5f; a.rollspeed = -2.5f; a.pitchspeed = 3.5f; a.yawspeed = -4.5f;
        a.lat = 12.5; a.lon = -34.25; a.alt = 56.5f; a.gps_fix = 6; a.gps_sats = 17; a.gps_hdop = 0.625f;
        a.battery_v = 25.5f; a.battery_a = -7.5f; a.battery_pct = -1;
        a.sensors_present = 4000000003u; a.sensors_enabled = 4000000004u; a.sensors_health = 4000000005u;
        a.rc_channels = 16; a.rc_count = 8; a.rc_rssi = 254; a.servo_count = 4; a.sticks_neutral = true;
        CHECK(sizeof a.rc / sizeof a.rc[0] == 8 && sizeof a.servo / sizeof a.servo[0] == 4);
        for (uint32_t i = 0; i < 8; ++i) a.rc[i] = 1001 + i;
        for (uint32_t i = 0; i < 4; ++i) a.servo[i] = 1101 + i;
        golden("MavState", system_mavlink_MavState_fields, a, b, kGoldenMavState, system_mavlink_MavState_size);
        CHECK(b.battery_pct == -1 && b.lat == 12.5 && b.lon == -34.25 && b.rc_count == 8 && b.rc[7] == 1008 &&
              b.servo_count == 4 && b.servo[3] == 1104 && b.armed && b.sticks_neutral && b.yaw == 1.5f &&
              std::strcmp(b.mode_name, a.mode_name) == 0);
        a.rc_count = 9;   // over the cap: refused, not cut
        uint8_t buf[system_mavlink_MavState_size];
        pb_ostream_t os = pb_ostream_from_buffer(buf, sizeof buf);
        CHECK(!pb_encode(&os, system_mavlink_MavState_fields, &a));
    }
    {
        system_mavlink_MavHealth a = system_mavlink_MavHealth_init_zero, b;
        a.ts_ms = 1234567890125; a.link = system_mavlink_MavLinkState_MavLinkState_MAV_LINK_UP;
        a.drive = system_mavlink_MavDriveState_MavDriveState_MAV_DRIVE_ESTOP; a.transport_open = true;
        a.hb_age_ms = 4000000006u; a.rx_frames = 5000000001; a.rx_crc_errors = 5000000002; a.rx_seq_gaps = 5000000003;
        a.rx_unknown = 5000000004; a.rx_dropped_bytes = 5000000005; a.tx_frames = 5000000006;
        a.tx_dropped_frames = 5000000007; a.setpoints = 5000000008; a.clamped = 5000000009;
        a.ack_timeouts = 5000000010; a.reopens = 5000000011; a.last_reason = 20;
        set(a.last_reason_name, "last_reason_19chars");
        golden("MavHealth", system_mavlink_MavHealth_fields, a, b, kGoldenMavHealth, system_mavlink_MavHealth_size);
        CHECK(b.drive == a.drive && b.hb_age_ms == a.hb_age_ms && b.reopens == a.reopens && b.last_reason == 20);
    }
    {
        system_mavlink_MavEvent a = system_mavlink_MavEvent_init_zero, b;
        a.ts_ms = 1234567890126; a.kind = system_mavlink_MavEventKind_MavEventKind_MAV_EV_REPLY;
        set(a.name, "event_name_19_chars"); a.code = 4000000007u; a.value = -2000000001; set(a.text, std::string(63, 't'));
        golden("MavEvent", system_mavlink_MavEvent_fields, a, b, kGoldenMavEvent, system_mavlink_MavEvent_size);
        CHECK(b.kind == a.kind && b.code == a.code && b.value == -2000000001 && std::strcmp(b.text, a.text) == 0);
    }
    {
        system_mavlink_MavRequest a = system_mavlink_MavRequest_init_zero, b;
        a.kind = system_mavlink_MavRequestKind_MavRequestKind_MAV_REQ_RELEASE; a.mode = 4; set(a.source, "source_15_chars");
        golden("MavRequest", system_mavlink_MavRequest_fields, a, b, kGoldenMavRequest, system_mavlink_MavRequest_size);
        CHECK(b.kind == a.kind && b.mode == 4 && std::strcmp(b.source, a.source) == 0);
    }
    {
        system_mavlink_MavReply a = system_mavlink_MavReply_init_zero, b;
        a.refuse = system_mavlink_MavRefuse_MavRefuse_MAV_REFUSE_UNKNOWN_REQUEST; set(a.reason, "reply_reason_19char");
        a.link = system_mavlink_MavLinkState_MavLinkState_MAV_LINK_SYNC;
        a.drive = system_mavlink_MavDriveState_MavDriveState_MAV_DRIVE_YIELDED;
        a.mode = 15; a.armed = true; a.ekf_position_ok = true;
        golden("MavReply", system_mavlink_MavReply_fields, a, b, kGoldenMavReply, system_mavlink_MavReply_size);
        CHECK(b.refuse == a.refuse && b.link == a.link && b.drive == a.drive && b.armed && b.ekf_position_ok);
    }
    {
        system_mavlink_MavRequestCast a = system_mavlink_MavRequestCast_init_zero, b;
        a.kind = system_mavlink_MavRequestKind_MavRequestKind_MAV_REQ_ESTOP; a.mode = 15; set(a.source, "cast_src_15_chr");
        golden("MavRequestCast", system_mavlink_MavRequestCast_fields, a, b, kGoldenMavRequestCast, system_mavlink_MavRequestCast_size);
        CHECK(b.kind == a.kind && b.mode == 15 && std::strcmp(b.source, a.source) == 0);
    }
    // the fields appended on 2026-12-29, alone: their numbers are fixed, too
    {
        system_mavlink_MavState a = system_mavlink_MavState_init_zero, b;
        a.samples = 255; a.heartbeat_age_ms = 4000000011u; a.attitude_age_ms = 4000000012u; a.position_age_ms = 4000000013u;
        a.gps_age_ms = 4000000014u; a.ekf_age_ms = 4000000015u; a.sys_age_ms = 4000000016u; a.rc_age_ms = 4000000017u;
        a.servo_age_ms = 4000000018u; a.parking_brake = system_mavlink_MavBrake_MavBrake_MAV_BRAKE_RELEASED;
        golden("MavState, appended", system_mavlink_MavState_fields, a, b, kGoldenMavState2, system_mavlink_MavState_size);
        CHECK(b.samples == 255 && b.servo_age_ms == 4000000018u && b.parking_brake == a.parking_brake);
    }
    {
        system_mavlink_MavHealth a = system_mavlink_MavHealth_init_zero, b;
        a.tx_withdrawn = 5000000012; a.cmds_refused = 5000000013;
        a.last_cmd_refuse = system_mavlink_MavCmdRefuse_MavCmdRefuse_MAV_CMD_DISABLED; set(a.config_error, std::string(63, 'e'));
        a.stops = 4000000021u; a.stop_tries = 4000000022u; a.stop_age_ms = 4000000023u;
        golden("MavHealth, appended", system_mavlink_MavHealth_fields, a, b, kGoldenMavHealth2, system_mavlink_MavHealth_size);
        CHECK(b.tx_withdrawn == 5000000012 && b.last_cmd_refuse == a.last_cmd_refuse);
    }
    std::printf(fails ? "mavlink_wire_test: %d FAILED\n" : "mavlink_wire_test: 7 messages match the prototype's wire, and the appended fields theirs\n", fails);
    return fails ? 1 : 0;
}
