#pragma once
// SPDX-License-Identifier: GPL-2.0-or-later
// Vevor 7-in-1 (YT60231 / YT60234) protocol.
// Ported from rtl_433, src/devices/vevor_7in1.c, Copyright (C) 2024 Bruno OCTAU (ProfBoc75).
// No ESPHome dependencies.
//
// Frame after the sync word CA 54:
//   AA KC II II BF TT TT HH WW WW GG DD DD RR RR UU LL LL xx SS yy
//
//   KC     type and channel, always 0
//   II     station ID
//   BF     battery flag, bit 7 = low
//   TT     temperature, offset 500, 0.1 °C
//   HH     humidity
//   WW     wind speed          (each byte sent + 1)
//   GG     wind gust
//   DD     wind direction      (each byte sent + 1)
//   RR     rain, bucket tips   (each byte sent + 1)
//   UU     UV index + 1, lower 5 bits
//   LL     illuminance         (each byte sent + 1), bit 15 = value x 10
//   xx yy  transmit counter, yy = xx + 1
//   SS     sum of all bytes before it

#include <cmath>
#include <cstdint>

namespace esphome {
namespace vevor7in1_decoder {

static constexpr int FRAME_BYTES = 21;

enum class Result { OK, OTHER_DEVICE, BAD_CHECKSUM, BAD_COUNTER };

struct Reading {
  uint16_t station_id{0};
  bool battery_low{false};
  float temperature{NAN};     // °C
  float humidity{NAN};        // %
  float wind_speed{NAN};      // km/h
  float wind_gust{NAN};       // km/h
  float wind_direction{NAN};  // °
  float rain{NAN};            // mm, running total
  float uv_index{NAN};
  float illuminance{NAN};  // lx
};

// Two-byte value where the station adds 1 to each byte separately. The low byte
// wraps from 0xFF to 0x00 without a carry, so the 1 has to be removed from each
// byte as well. Subtracting 257 from the whole value would be 256 too low there.
inline uint16_t word_minus_one(const uint8_t *b) {
  return (uint16_t) ((uint8_t) (b[0] - 1) << 8 | (uint8_t) (b[1] - 1));
}

inline Result decode(const uint8_t *b, Reading &r) {
  if (b[0] != 0xAA || b[1] != 0x00)
    return Result::OTHER_DEVICE;

  uint8_t sum = 0;
  for (int i = 0; i < 19; i++)
    sum += b[i];
  if (sum != b[19])
    return Result::BAD_CHECKSUM;
  if (b[20] != (uint8_t) (b[18] + 1))
    return Result::BAD_COUNTER;

  const uint16_t light = word_minus_one(b + 16);
  const int uv = (b[15] & 0x1F) - 1;

  r.station_id = b[2] << 8 | b[3];
  r.battery_low = (b[4] & 0x80) != 0;
  r.temperature = ((b[5] << 8 | b[6]) - 500) * 0.1f;
  r.humidity = b[7];
  r.wind_speed = word_minus_one(b + 8) / 8.333f;
  r.wind_gust = b[10] / 1.25f;
  r.wind_direction = word_minus_one(b + 11) & 0x0FFF;
  r.rain = word_minus_one(b + 13) * 0.233f;
  if (uv >= 0)
    r.uv_index = uv;
  r.illuminance = (light & 0x8000) ? (light & 0x7FFF) * 10.0f : light;
  return Result::OK;
}

}  // namespace vevor7in1_decoder
}  // namespace esphome
