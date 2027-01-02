// chair.hh: the values of system.drive as plain C++ for the cores: no Theia, no protobuf, no allocation.
// A core takes and gives these; only the node around it knows the messages (system/drive/package.art says what each
// value means). One clock: every *_ns is CLOCK_MONOTONIC of the chair's computer, and 0 means "not known".
#pragma once
#include <array>
#include <cmath>
#include <cstdint>

namespace chair {

constexpr double kPi = 3.14159265358979323846;
inline double wrap(double a) { return std::remainder(a, 2 * kPi); }

struct Pose2 { double x = 0, y = 0, heading = 0; };
// b given in a's frame -> in the frame a is given in
inline Pose2 compose(const Pose2& a, const Pose2& b) {
    const double c = std::cos(a.heading), s = std::sin(a.heading);
    return {a.x + c * b.x - s * b.y, a.y + s * b.x + c * b.y, wrap(a.heading + b.heading)};
}
inline Pose2 inverse(const Pose2& a) {
    const double c = std::cos(a.heading), s = std::sin(a.heading);
    return {-c * a.x - s * a.y, s * a.x - c * a.y, wrap(-a.heading)};
}

struct PoseAt {
    uint64_t t_ns = 0; uint32_t epoch = 0; Pose2 p; float v = 0, w = 0;
    float sigma_xy = 0, sigma_heading = 0, clock_err_ms = 0;
};

enum class Cls : uint8_t { unknown, floor, kerb, stairs_or_drop, ramp, wall, door, glass, furniture, person, vehicle,
                           mobility, vegetation, other_obstacle };                                // = system.spr SprClass
enum class Use : uint8_t { unknown, sidewalk, road, bike_lane, crosswalk, terrain, parking, other_ground, bike_lane_red,
                           bike_lane_green };                                                     // = SprGroundUse

// A view on a map somebody else owns. Cell (ix, iy), i = iy * nx + ix; its centre is (x0 + ix res, y0 + iy res) in
// base_link of `pose`. age: 0.05 s steps, 255 = never seen. Not seen is never free.
struct MapView {
    uint64_t t_ns = 0; uint32_t epoch = 0; Pose2 pose;
    float res = 0, x0 = 0, y0 = 0; uint32_t nx = 0, ny = 0;
    const uint8_t *cls = nullptr, *use = nullptr, *age = nullptr;
    bool valid() const { return t_ns && res > 0 && nx && ny && cls && use && age; }
    bool cell(double bx, double by, uint32_t& i) const {          // base_link point -> index
        const double fx = std::floor((bx - x0) / res + 0.5), fy = std::floor((by - y0) / res + 0.5);
        if (!(fx >= 0 && fy >= 0 && fx < nx && fy < ny)) return false;
        i = uint32_t(fy) * nx + uint32_t(fx); return true;
    }
};

enum class TrackKind : uint8_t { unknown, person, cyclist, vehicle, animal };
struct Track {
    uint32_t id = 0; TrackKind kind = TrackKind::unknown;
    float x = 0, y = 0, vx = 0, vy = 0, p_xx = 0, p_xy = 0, p_yy = 0, sigma_v = 0, radius = 0.25f;
    uint64_t seen_ns = 0; uint32_t looks = 0;
};
struct Tracks { uint64_t t_ns = 0; uint32_t epoch = 0, n = 0; std::array<Track, 32> t{}; };

enum class NearKind : uint8_t { none, thing, edge, touch };
struct Near { uint32_t sensor = 0; NearKind kind = NearKind::none; bool ok = false;
              float x = 0, y = 0, yaw = 0, half_fov = 0, range = 0, drop = 0; uint64_t t_ns = 0; };
struct Nears { uint32_t n = 0; std::array<Near, 16> r{}; };

enum class Driver : uint8_t { unknown, nobody, rider, helper, self };
struct Stick { uint64_t t_ns = 0; bool link = false, button = false, brake_closed = true;
               float ahead = 0, right = 0; Driver driver = Driver::unknown; };

enum class Command : uint8_t { stop, go, slow, creep, wait, yield, detour, back_up, follow, park, hand_over };
enum class Side : uint8_t { any, left, right };
enum class Reason : uint8_t { none, person, group, thing, road, crossing, unknown_ground, no_room, step, traffic, goal,
                              asked, fault, brake, no_stick, no_pose, no_map, no_tracks };
struct Permit {
    uint32_t seq = 0; uint64_t t_ns = 0; uint32_t valid_ms = 0, generation = 0;
    Command command = Command::stop; Reason reason = Reason::none; Side side = Side::any;
    float v_max = 0, room = 0; bool has_goal = false; Pose2 goal; uint32_t target = 0, leg = 0;
    bool fresh(uint64_t now) const { return t_ns && now >= t_ns && now - t_ns <= uint64_t(valid_ms > 500 ? 500 : valid_ms) * 1000000ull; }
};

enum class PlanResult : uint8_t { none, good, stop, late, fail };
struct PlanPoint { float t = 0, x = 0, y = 0, heading = 0, v = 0, w = 0; };
struct Plan {
    uint32_t seq = 0; uint64_t t_ns = 0; uint32_t epoch = 0, permit_seq = 0, generation = 0;
    PlanResult result = PlanResult::none; float solve_ms = 0;
    uint32_t n_way = 0, n_stop = 0; std::array<PlanPoint, 48> way{}; std::array<PlanPoint, 24> stop{};
};

enum class CheckResult : uint8_t { none, passed, stopped, warned };
struct Check { CheckResult result = CheckResult::none; Reason reason = Reason::none;
               float x = 0, y = 0, map_age_ms = 0, pose_age_ms = 0; };

enum class WishKind : uint8_t { none, go, stop, goal, park, yes, no, faster, slower, left, right, resume, what };
struct Wish { uint32_t seq = 0; uint64_t t_ns = 0; uint32_t valid_ms = 0, source = 0; WishKind kind = WishKind::none;
              Pose2 at; bool has_heading = false; };

}  // namespace chair
