// WRITTEN by chariot-device tools/numbers.py from geometry/chair-numbers.yaml. Do not edit: change the table.
// Metres, seconds, radians. No program keeps its own value of any of these.
#pragma once

namespace chair::num {
constexpr int kVersion = 1;
constexpr const char* kSource = "c5b88156962c8473";
constexpr double speed_max         = 1.5;   // owner: no faster in any mode
constexpr double speed_start       = 0.8;   // owner: self-driving begins with it
constexpr double speed_slow        = 0.5;   // proposal: near something: slow
constexpr double speed_creep       = 0.2;   // proposal: nearer: creep
constexpr double speed_back        = 0.5;   // proposal: backwards, by itself
constexpr double turn_max          = 1.0;   // proposal: rad/s
constexpr double accel_max         = 0.6;   // proposal: m/s2, for comfort
constexpr double decel_comfort     = 0.7;   // proposal: m/s2, a stop that is planned
constexpr double decel_sure        = 1.0;   // assumed: m/s2, what every stopping way is computed with
constexpr double brake_delay       = 0.1;   // assumed: from a command leaving the last check to the first change of speed; a program that decides in steps adds its own step
constexpr double turn_accel_max    = 1.5;   // assumed: rad/s2
constexpr double turn_radius_min   = 0.8;   // proposal: self-driven manoeuvres are a car's: no turning on the spot
constexpr double box_front         = 0.95;  // owner: driving box, ahead of the rear axle
constexpr double box_rear          = 0.25;  // owner: behind it
constexpr double box_side          = 0.45;  // owner: to each side
constexpr double hull_front        = 0.848; // measured: outline, ahead of the rear axle
constexpr double hull_rear         = 0.159; // measured: behind it
constexpr double hull_side         = 0.32;  // measured: to each side
constexpr double caster_x          = 0.63;  // measured: casters' swivels, ahead of the rear axle
constexpr double caster_y          = 0.28;  // measured: to each side
constexpr double caster_swing      = 0.162; // derived: circle round a swivel that the turning caster needs
constexpr double park_room         = 0.05;  // proposal: while parking at creep speed: outline and casters with so much more, instead of the driving box, never wider than it. Simulation only until the owner says so
constexpr double goal_near         = 0.3;   // proposal: base_link so near to the goal: arrived
constexpr double park_near         = 0.06;  // proposal: the same while parking
constexpr double park_turn         = 0.061; // proposal: rad, 3.5 degrees: so straight is parked
constexpr double plan_spare        = 0.03;  // proposal: so much more than the last check asks for is planned with
constexpr double wheelbase         = 0.57;  // measured: rear axle to the casters' wheels, driving ahead
constexpr double track             = 0.565; // measured: rear wheel to rear wheel
constexpr double person_slow       = 0.3;   // owner: nearer to a person than this: slow
constexpr double person_creep      = 0.2;   // owner: creep
constexpr double person_stop       = 0.1;   // owner: stop
constexpr double road_slow         = 0.3;   // owner: the normal distance to a road and to unknown ground; less: slow
constexpr double road_creep        = 0.2;   // proposal: creep
constexpr double road_stop         = 0.1;   // proposal: stop and hand over
constexpr double thing_slow        = 0.2;   // proposal: nearer to a thing than this: slow
constexpr double thing_creep       = 0.1;   // proposal: creep
constexpr double thing_stop        = 0.0;   // proposal: stop: it would touch
constexpr double better_hold       = 0.03;  // proposal: a word about room gets better only with so much more
constexpr double step_self         = 0.02;  // owner: highest step the chair takes by itself
constexpr double step_rider        = 0.04;  // owner: with the rider in control, slow and straight
constexpr double head_height       = 1.4;   // owner: seated head
constexpr double head_room         = 0.2;   // proposal: over it
constexpr double stand_to_brake    = 5.0;   // owner: standing so long in self-driving closes the parking brake
constexpr double hold_to_self      = 2.0;   // owner: button and push held so long, then both let go: self-driving
constexpr double command_age_max   = 0.3;   // proposal: an older command does not drive, on Linux and on the controller
constexpr double permit_age_max    = 0.5;   // proposal: an older permission of the rules is none
constexpr double plan_age_max      = 0.5;   // proposal: an older plan: its way to stop is taken
constexpr double solve_time_max    = 0.1;   // proposal: a later answer of the solver is not used
constexpr double pose_age_max      = 0.2;   // proposal: an older pose: stop
constexpr double view_age_front    = 0.2;   // proposal: longest age of what is ahead, from the capture; older: slow
constexpr double view_age_other    = 0.3;   // proposal: of the sides and behind
constexpr double view_age_stop     = 0.6;   // proposal: older than this in the direction of travel: stop
}  // namespace chair::num
