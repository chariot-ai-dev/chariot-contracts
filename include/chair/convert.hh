// convert.hh: system.drive's messages <-> chair.hh's plain values. For nodes; a core never includes it.
// A number outside an enum's range becomes the value that means "unknown" or "stop", never a friendly one.
#pragma once
#include <algorithm>

#include "chair/chair.hh"
#include "system/drive/drive.pb.h"

namespace chair {

template <class E, class M> E in(M v, E last, E otherwise) {
    const long n = long(v);
    return n < 0 || n > long(last) ? otherwise : E(uint8_t(n));
}

inline PoseAt from(const system_drive_PoseOdom& m) {
    PoseAt p;
    p.t_ns = m.clock == system_drive_DriveClock_DriveClock_DRIVE_CLOCK_MONO ? m.t_ns : 0;
    p.epoch = m.epoch; p.p = {m.x, m.y, m.heading}; p.v = m.v; p.w = m.w;
    p.sigma_xy = m.sigma_xy; p.sigma_heading = m.sigma_heading; p.clock_err_ms = m.clock_err_ms;
    return p;
}
inline system_drive_PoseOdom to(const PoseAt& p) {
    system_drive_PoseOdom m = system_drive_PoseOdom_init_zero;
    m.t_ns = p.t_ns; m.clock = p.t_ns ? system_drive_DriveClock_DriveClock_DRIVE_CLOCK_MONO : system_drive_DriveClock_DriveClock_DRIVE_CLOCK_NONE;
    m.epoch = p.epoch; m.x = p.p.x; m.y = p.p.y; m.heading = p.p.heading; m.v = p.v; m.w = p.w;
    m.sigma_xy = p.sigma_xy; m.sigma_heading = p.sigma_heading; m.clock_err_ms = p.clock_err_ms;
    return m;
}

// The header says where the cells are; `cells` is its chunk. Not valid() when the two do not fit.
inline MapView from(const system_drive_GroundMapHeader& m, const uint8_t* cells, size_t bytes) {
    MapView v;
    const uint64_t n = uint64_t(m.nx) * m.ny;
    if (m.version != 1 || m.clock != system_drive_DriveClock_DriveClock_DRIVE_CLOCK_MONO || !cells || !n || m.nx > 1024 || m.ny > 1024 ||
        bytes < 3 * n || m.chunk_bytes != 3 * n || !(m.res > 0))
        return v;
    v.t_ns = m.t_ns; v.epoch = m.epoch; v.pose = {m.x, m.y, m.heading}; v.res = m.res; v.x0 = m.x0; v.y0 = m.y0;
    v.nx = m.nx; v.ny = m.ny; v.cls = cells; v.use = cells + n; v.age = cells + 2 * n;
    return v;
}

inline Tracks from(const system_drive_TrackSet& m) {
    Tracks s;
    if (m.clock != system_drive_DriveClock_DriveClock_DRIVE_CLOCK_MONO) return s;
    s.t_ns = m.t_ns; s.epoch = m.epoch; s.n = std::min<uint32_t>(m.tracks_count, s.t.size());
    for (uint32_t i = 0; i < s.n; ++i) {
        const auto& a = m.tracks[i]; auto& b = s.t[i];
        b.id = a.id; b.kind = in(a.kind, TrackKind::animal, TrackKind::unknown);
        b.x = a.x; b.y = a.y; b.vx = a.vx; b.vy = a.vy; b.p_xx = a.p_xx; b.p_xy = a.p_xy; b.p_yy = a.p_yy;
        b.sigma_v = a.sigma_v; b.radius = a.radius; b.seen_ns = a.seen_ns; b.looks = a.looks;
    }
    return s;
}
inline system_drive_TrackSet to(const Tracks& s, uint32_t seq, bool sim_truth) {
    system_drive_TrackSet m = system_drive_TrackSet_init_zero;
    m.seq = seq; m.t_ns = s.t_ns; m.epoch = s.epoch; m.sim_truth = sim_truth;
    m.clock = s.t_ns ? system_drive_DriveClock_DriveClock_DRIVE_CLOCK_MONO : system_drive_DriveClock_DriveClock_DRIVE_CLOCK_NONE;
    m.tracks_count = std::min<uint32_t>(s.n, s.t.size());
    for (uint32_t i = 0; i < m.tracks_count; ++i) {
        const auto& a = s.t[i]; auto& b = m.tracks[i];
        b.id = a.id; b.kind = decltype(b.kind)(a.kind);
        b.x = a.x; b.y = a.y; b.vx = a.vx; b.vy = a.vy; b.p_xx = a.p_xx; b.p_xy = a.p_xy; b.p_yy = a.p_yy;
        b.sigma_v = a.sigma_v; b.radius = a.radius; b.seen_ns = a.seen_ns; b.looks = a.looks;
    }
    return m;
}

inline Nears from(const system_drive_NearSet& m) {
    Nears s; s.n = std::min<uint32_t>(m.readings_count, s.r.size());
    for (uint32_t i = 0; i < s.n; ++i) {
        const auto& a = m.readings[i]; auto& b = s.r[i];
        b.sensor = a.sensor; b.kind = in(a.kind, NearKind::touch, NearKind::none); b.ok = a.ok;
        b.x = a.x; b.y = a.y; b.yaw = a.yaw; b.half_fov = a.half_fov; b.range = a.range; b.drop = a.drop; b.t_ns = a.t_ns;
    }
    return s;
}

inline Stick from(const system_drive_StickState& m) {
    Stick s; s.t_ns = m.t_ns; s.link = m.link; s.button = m.button; s.brake_closed = m.brake_closed;
    s.ahead = m.ahead; s.right = m.right; s.driver = in(m.driver, Driver::self, Driver::unknown);
    return s;
}
inline system_drive_StickState to(const Stick& s, uint32_t seq) {
    system_drive_StickState m = system_drive_StickState_init_zero;
    m.seq = seq; m.t_ns = s.t_ns; m.link = s.link; m.button = s.button; m.ahead = s.ahead; m.right = s.right;
    m.driver = decltype(m.driver)(s.driver); m.brake_closed = s.brake_closed;
    return m;
}

inline Permit from(const system_drive_DrivePermit& m) {
    Permit p; p.seq = m.seq; p.t_ns = m.t_ns; p.valid_ms = m.valid_ms; p.generation = m.generation;
    p.command = in(m.command, Command::hand_over, Command::stop); p.reason = in(m.reason, Reason::no_tracks, Reason::none);
    p.side = in(m.side, Side::right, Side::any); p.v_max = m.v_max; p.room = m.room; p.has_goal = m.has_goal;
    p.goal = {m.goal_x, m.goal_y, m.goal_heading}; p.target = m.target; p.leg = m.leg;
    return p;
}
inline system_drive_DrivePermit to(const Permit& p) {
    system_drive_DrivePermit m = system_drive_DrivePermit_init_zero;
    m.seq = p.seq; m.t_ns = p.t_ns; m.valid_ms = p.valid_ms; m.generation = p.generation;
    m.command = decltype(m.command)(p.command); m.reason = decltype(m.reason)(p.reason); m.side = decltype(m.side)(p.side);
    m.v_max = p.v_max; m.room = p.room; m.has_goal = p.has_goal;
    m.goal_x = p.goal.x; m.goal_y = p.goal.y; m.goal_heading = p.goal.heading; m.target = p.target; m.leg = p.leg;
    return m;
}

inline PlanPoint from(const system_drive_PlanPoint& a) { return {a.t, a.x, a.y, a.heading, a.v, a.w}; }
inline system_drive_PlanPoint to(const PlanPoint& a) {
    system_drive_PlanPoint m = system_drive_PlanPoint_init_zero;
    m.t = a.t; m.x = a.x; m.y = a.y; m.heading = a.heading; m.v = a.v; m.w = a.w;
    return m;
}
inline Plan from(const system_drive_DrivePlan& m) {
    Plan p; p.seq = m.seq; p.t_ns = m.t_ns; p.epoch = m.epoch; p.permit_seq = m.permit_seq; p.generation = m.generation;
    p.result = in(m.result, PlanResult::fail, PlanResult::fail); p.solve_ms = m.solve_ms;
    p.n_way = std::min<uint32_t>(m.way_count, p.way.size()); p.n_stop = std::min<uint32_t>(m.stop_count, p.stop.size());
    for (uint32_t i = 0; i < p.n_way; ++i) p.way[i] = from(m.way[i]);
    for (uint32_t i = 0; i < p.n_stop; ++i) p.stop[i] = from(m.stop[i]);
    return p;
}
inline system_drive_DrivePlan to(const Plan& p) {
    system_drive_DrivePlan m = system_drive_DrivePlan_init_zero;
    m.seq = p.seq; m.t_ns = p.t_ns; m.epoch = p.epoch; m.permit_seq = p.permit_seq; m.generation = p.generation;
    m.result = decltype(m.result)(p.result); m.solve_ms = p.solve_ms;
    m.way_count = std::min<uint32_t>(p.n_way, p.way.size()); m.stop_count = std::min<uint32_t>(p.n_stop, p.stop.size());
    for (uint32_t i = 0; i < m.way_count; ++i) m.way[i] = to(p.way[i]);
    for (uint32_t i = 0; i < m.stop_count; ++i) m.stop[i] = to(p.stop[i]);
    return m;
}

inline system_drive_CheckState to(const Check& c, uint32_t seq, uint64_t t_ns) {
    system_drive_CheckState m = system_drive_CheckState_init_zero;
    m.seq = seq; m.t_ns = t_ns; m.result = decltype(m.result)(c.result); m.reason = decltype(m.reason)(c.reason);
    m.x = c.x; m.y = c.y; m.map_age_ms = c.map_age_ms; m.pose_age_ms = c.pose_age_ms;
    return m;
}

inline Wish from(const system_drive_Wish& m) {
    Wish w; w.seq = m.seq; w.t_ns = m.t_ns; w.valid_ms = m.valid_ms; w.source = m.source;
    w.kind = in(m.kind, WishKind::what, WishKind::none); w.at = {m.x, m.y, m.heading}; w.has_heading = m.has_heading;
    return w;
}

}  // namespace chair
