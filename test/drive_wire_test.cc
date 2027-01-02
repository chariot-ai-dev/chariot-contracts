// system.drive: the plain values (chair.hh) and the messages agree, at their limits and with nonsense in them.
#include <cstdio>
#include <cstdlib>
#include <pb_decode.h>
#include <pb_encode.h>
#include <vector>

#include "chair/convert.hh"
#include "chair/numbers.hh"

#define CHECK(c) do { if (!(c)) { std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); std::exit(1); } } while (0)
#define SAME(plain, wire) static_assert(int(plain) == int(wire), #plain)
SAME(chair::Command::hand_over, system_drive_DriveCommand_DriveCommand_DRIVE_HAND_OVER);
SAME(chair::Command::follow, system_drive_DriveCommand_DriveCommand_DRIVE_FOLLOW);
SAME(chair::Command::stop, system_drive_DriveCommand_DriveCommand_DRIVE_STOP);
SAME(chair::Reason::brake, system_drive_DriveReason_DriveReason_DRIVE_WHY_BRAKE);
SAME(chair::Reason::no_stick, system_drive_DriveReason_DriveReason_DRIVE_WHY_NO_STICK);
SAME(chair::Reason::no_tracks, system_drive_DriveReason_DriveReason_DRIVE_WHY_NO_TRACKS);
SAME(chair::Reason::unknown_ground, system_drive_DriveReason_DriveReason_DRIVE_WHY_UNKNOWN_GROUND);
SAME(chair::Side::right, system_drive_DriveSide_DriveSide_DRIVE_SIDE_RIGHT);
SAME(chair::Driver::self, system_drive_DriverKind_DriverKind_DRIVER_SELF);
SAME(chair::TrackKind::animal, system_drive_TrackKind_TrackKind_TRACK_ANIMAL);
SAME(chair::NearKind::touch, system_drive_NearKind_NearKind_NEAR_TOUCH);
SAME(chair::PlanResult::fail, system_drive_PlanResult_PlanResult_PLAN_RESULT_FAIL);
SAME(chair::CheckResult::warned, system_drive_CheckResult_CheckResult_CHECK_WARNED);
SAME(chair::WishKind::what, system_drive_WishKind_WishKind_WISH_WHAT);

template <class M> M wire(const M& m, const pb_msgdesc_t* d, size_t limit) {
    std::vector<uint8_t> b(limit);
    pb_ostream_t o = pb_ostream_from_buffer(b.data(), b.size());
    CHECK(pb_encode(&o, d, &m));
    M r{};
    pb_istream_t i = pb_istream_from_buffer(b.data(), o.bytes_written);
    CHECK(pb_decode(&i, d, &r));
    return r;
}

// the steps are in order, and a permission outlives no plan
static_assert(chair::num::person_slow > chair::num::person_creep && chair::num::person_creep > chair::num::person_stop);
static_assert(chair::num::speed_start <= chair::num::speed_max && chair::num::command_age_max <= chair::num::permit_age_max);

int main() {
    // one TIPC message holds the largest of them
    static_assert(system_drive_DrivePlan_size < 60000 && system_drive_TrackSet_size < 60000 && system_drive_GroundMapHeader_size < 60000);

    chair::Plan p; p.seq = 7; p.t_ns = 1ull << 60; p.result = chair::PlanResult::good; p.n_way = 48; p.n_stop = 24;
    for (int i = 0; i < 48; ++i) p.way[i] = {float(i), -1e3f, 2e3f, -3.1f, -1.5f, 0.7f};
    p.stop[23].v = -0.25f;
    const auto q = chair::from(wire(chair::to(p), &system_drive_DrivePlan_msg, system_drive_DrivePlan_size));
    CHECK(q.n_way == 48 && q.n_stop == 24 && q.way[47].t == 47 && q.way[47].w == 0.7f && q.stop[23].v == -0.25f && q.t_ns == 1ull << 60);

    chair::Permit a; a.t_ns = 1000000000; a.valid_ms = 60000; a.command = chair::Command::park; a.v_max = 0.5f; a.goal = {1, 2, 3}; a.has_goal = true;
    const auto b = chair::from(wire(chair::to(a), &system_drive_DrivePermit_msg, system_drive_DrivePermit_size));
    CHECK(b.command == chair::Command::park && b.goal.heading == 3 && b.has_goal);
    CHECK(b.fresh(1500000000) && !b.fresh(1500000001));        // half a second at most, whatever it says
    CHECK(!b.fresh(999999999) && !chair::Permit{}.fresh(0));    // from the future; never made

    auto m = chair::to(a); m.command = decltype(m.command)(77);
    CHECK(chair::from(m).command == chair::Command::stop);      // a command nobody knows is a stop

    chair::Tracks t; t.t_ns = 5; t.n = 32; t.t[31] = {9, chair::TrackKind::person, 1, 2, 3, 4, .1f, 0, .1f, .2f, .3f, 4, 2};
    auto w = wire(chair::to(t, 1, false), &system_drive_TrackSet_msg, system_drive_TrackSet_size);
    CHECK(chair::from(w).n == 32 && chair::from(w).t[31].vy == 4);
    w.clock = system_drive_DriveClock_DriveClock_DRIVE_CLOCK_NONE;
    CHECK(chair::from(w).t_ns == 0 && chair::from(w).n == 0);   // another clock: nothing in it counts

    std::vector<uint8_t> cells(3 * 160 * 160);
    system_drive_GroundMapHeader h = system_drive_GroundMapHeader_init_zero;
    h.version = 1; h.t_ns = 1; h.clock = system_drive_DriveClock_DriveClock_DRIVE_CLOCK_MONO; h.res = 0.1f; h.nx = h.ny = 160; h.x0 = h.y0 = -7.95f;
    h.chunk_bytes = uint32_t(cells.size());
    const auto v = chair::from(h, cells.data(), cells.size());
    uint32_t i = 0;
    CHECK(v.valid() && v.cell(0.04, 0.04, i) && i == 80 * 160 + 80 && !v.cell(8.1, 0, i) && !v.cell(NAN, 0, i));
    CHECK(!chair::from(h, cells.data(), cells.size() - 1).valid());
    h.res = 0; CHECK(!chair::from(h, cells.data(), cells.size()).valid());

    const auto c = chair::compose({1, 2, chair::kPi / 2}, {1, 0, 0});
    const auto d = chair::compose(chair::inverse({1, 2, chair::kPi / 2}), c);
    CHECK(std::fabs(c.x - 1) < 1e-12 && std::fabs(c.y - 3) < 1e-12 && std::fabs(d.x - 1) < 1e-12 && std::fabs(d.y) < 1e-12);
    std::puts("drive_wire_test: ok");
}
