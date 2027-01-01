// The signal schema (system.signals) on the wire: the enum values and the field numbers are fixed at compile time, every
// field survives with its largest value, a request is the bytes written down here, and a `why` that is too long is refused.
#include <cstdio>
#include <cstring>
#include <pb_decode.h>
#include <pb_encode.h>
#include "system/signals/signals.pb.h"

static int fails = 0;
#define CHECK(c) do { if (!(c)) { std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); ++fails; } } while (0)

#define VALUE(e, v, n) static_assert(system_signals_##e##_##e##_##v == n, #v)
#define COUNT(e, n) static_assert(_system_signals_##e##_ARRAYSIZE == n, #e " has a new value: add it here")
VALUE(SignalTurn, SIGNAL_TURN_NONE, 0);
VALUE(SignalTurn, SIGNAL_TURN_LEFT, 1);
VALUE(SignalTurn, SIGNAL_TURN_RIGHT, 2);
COUNT(SignalTurn, 3);
VALUE(SignalSound, SIGNAL_SOUND_NONE, 0);
VALUE(SignalSound, SIGNAL_SOUND_CHIME, 1);
VALUE(SignalSound, SIGNAL_SOUND_HORN, 2);
VALUE(SignalSound, SIGNAL_SOUND_BACK, 3);
COUNT(SignalSound, 4);
VALUE(SignalLight, SIGNAL_LIGHT_AUTO, 0);
VALUE(SignalLight, SIGNAL_LIGHT_OFF, 1);
VALUE(SignalLight, SIGNAL_LIGHT_ON, 2);
COUNT(SignalLight, 3);
VALUE(SignalSource, SIGNAL_SRC_NONE, 0);
VALUE(SignalSource, SIGNAL_SRC_PERSON, 1);
VALUE(SignalSource, SIGNAL_SRC_DRIVE, 2);
COUNT(SignalSource, 3);

#define FIELD(m, f, n) static_assert(system_signals_##m##_##f##_tag == n, #m "." #f)
FIELD(SignalRequest, ts_ms, 1);    FIELD(SignalRequest, source, 2);   FIELD(SignalRequest, turn, 3);
FIELD(SignalRequest, waits, 4);    FIELD(SignalRequest, fault, 5);    FIELD(SignalRequest, dark, 6);
FIELD(SignalRequest, reverses, 7); FIELD(SignalRequest, light, 8);    FIELD(SignalRequest, horn_seq, 9);
FIELD(SignalRequest, valid_ms, 10);
FIELD(SignalState, ts_ms, 1); FIELD(SignalState, seq, 2); FIELD(SignalState, left, 3);
FIELD(SignalState, right, 4); FIELD(SignalState, stop, 5); FIELD(SignalState, tail, 6);
FIELD(SignalState, back, 7); FIELD(SignalState, sound, 8); FIELD(SignalState, sound_seq, 9);
FIELD(SignalState, period_ms, 10); FIELD(SignalState, on_ms, 11); FIELD(SignalState, phase_ms, 12);
FIELD(SignalState, why, 13); FIELD(SignalState, outputs, 14);

int main() {
    {
        system_signals_SignalRequest a = system_signals_SignalRequest_init_zero, b = a;
        a.ts_ms = ~0ULL; a.source = _system_signals_SignalSource_MAX; a.turn = _system_signals_SignalTurn_MAX;
        a.waits = a.fault = a.dark = a.reverses = true; a.light = _system_signals_SignalLight_MAX;
        a.horn_seq = 0xFFFFFFFFu; a.valid_ms = 0xFFFFFFFEu;
        uint8_t buf[system_signals_SignalRequest_size];
        pb_ostream_t os = pb_ostream_from_buffer(buf, sizeof buf);
        CHECK(pb_encode(&os, system_signals_SignalRequest_fields, &a));
        std::printf("SignalRequest full: %zu of %d bytes\n", os.bytes_written, (int)system_signals_SignalRequest_size);
        pb_istream_t is = pb_istream_from_buffer(buf, os.bytes_written);
        CHECK(pb_decode(&is, system_signals_SignalRequest_fields, &b));
        CHECK(b.ts_ms == a.ts_ms && b.source == a.source && b.turn == a.turn && b.waits && b.fault && b.dark && b.reverses &&
              b.light == a.light && b.horn_seq == a.horn_seq && b.valid_ms == a.valid_ms);
    }
    {   // protobuf's encoding of {ts_ms 300, PERSON, LEFT, horn_seq 5, valid_ms 1000}, written out by hand
        const uint8_t want[] = {0x08, 0xAC, 0x02, 0x10, 0x01, 0x18, 0x01, 0x48, 0x05, 0x50, 0xE8, 0x07};
        system_signals_SignalRequest a = system_signals_SignalRequest_init_zero;
        a.ts_ms = 300; a.source = system_signals_SignalSource_SignalSource_SIGNAL_SRC_PERSON;
        a.turn = system_signals_SignalTurn_SignalTurn_SIGNAL_TURN_LEFT; a.horn_seq = 5; a.valid_ms = 1000;
        uint8_t buf[system_signals_SignalRequest_size];
        pb_ostream_t os = pb_ostream_from_buffer(buf, sizeof buf);
        CHECK(pb_encode(&os, system_signals_SignalRequest_fields, &a));
        CHECK(os.bytes_written == sizeof want && std::memcmp(buf, want, sizeof want) == 0);
    }
    {
        system_signals_SignalState a = system_signals_SignalState_init_zero, b = a;
        static_assert(sizeof a.why == 48, "why");
        a.ts_ms = ~0ULL; a.seq = 0xFFFFFFFFu; a.left = a.right = a.stop = a.tail = a.back = true;
        a.sound = _system_signals_SignalSound_MAX; a.sound_seq = 0xFFFFFFFEu; a.period_ms = 0xFFFFFFFDu; a.on_ms = 0xFFFFFFFCu;
        a.phase_ms = 0xFFFFFFFBu; std::memset(a.why, 'w', 47); a.outputs = 0xFFFFFFFAu;
        uint8_t buf[system_signals_SignalState_size];
        pb_ostream_t os = pb_ostream_from_buffer(buf, sizeof buf);
        CHECK(pb_encode(&os, system_signals_SignalState_fields, &a));
        std::printf("SignalState full: %zu of %d bytes\n", os.bytes_written, (int)system_signals_SignalState_size);
        pb_istream_t is = pb_istream_from_buffer(buf, os.bytes_written);
        CHECK(pb_decode(&is, system_signals_SignalState_fields, &b));
        CHECK(b.ts_ms == a.ts_ms && b.seq == a.seq && b.left && b.right && b.stop && b.tail && b.back &&
              b.sound == a.sound && b.sound_seq == a.sound_seq && b.period_ms == a.period_ms && b.on_ms == a.on_ms &&
              b.phase_ms == a.phase_ms && std::strcmp(b.why, a.why) == 0 && b.outputs == a.outputs);
    }
    {   // field 13 with 48 characters and their end do not fit into 48 bytes
        uint8_t in[2 + 48] = {0x6A, 48};
        std::memset(in + 2, 'w', 48);
        system_signals_SignalState b = system_signals_SignalState_init_zero;
        pb_istream_t is = pb_istream_from_buffer(in, sizeof in);
        CHECK(!pb_decode(&is, system_signals_SignalState_fields, &b));
    }
    std::printf(fails ? "signals_wire_test: %d FAILED\n" : "signals_wire_test: ok\n", fails);
    return fails ? 1 : 0;
}
