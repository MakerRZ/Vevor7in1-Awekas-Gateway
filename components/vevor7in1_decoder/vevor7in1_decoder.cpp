// SPDX-License-Identifier: GPL-2.0-or-later
#include "vevor7in1_decoder.h"

#include <cmath>
#include <cstring>

#include "esphome/core/hal.h"
#include "esphome/core/helpers.h"
#include "esphome/core/log.h"

// format_hex_pretty moved to this header in newer ESPHome versions
#if __has_include("esphome/core/alloc_helpers.h")
#include "esphome/core/alloc_helpers.h"
#endif

namespace esphome {
namespace vevor7in1_decoder {

static const char *const TAG = "vevor7in1";
static const uint32_t REPEAT_WINDOW_MS = 1000;

static void publish_value(sensor::Sensor *s, float value) {
  if (s != nullptr && !std::isnan(value))
    s->publish_state(value);
}

void Vevor7in1Decoder::dump_config() {
  ESP_LOGCONFIG(TAG, "Vevor 7-in-1 decoder:");
  if (this->station_id_ == 0) {
    ESP_LOGCONFIG(TAG, "  Station ID: any");
  } else {
    ESP_LOGCONFIG(TAG, "  Station ID: 0x%04X", this->station_id_);
  }
  ESP_LOGCONFIG(TAG, "  Rain filter: %s", YESNO(this->rain_filter_));
  ESP_LOGCONFIG(TAG, "  Illuminance filter: %s", YESNO(this->illuminance_filter_));
}

void Vevor7in1Decoder::on_packet(const std::vector<uint8_t> &packet, float freq_offset, float rssi, uint8_t lqi) {
  if (packet.size() < FRAME_BYTES)
    return;

  // The station sends every frame twice. Skip the repeat of a valid frame without logging it.
  const uint32_t now = millis();
  if (now - this->last_frame_ms_ < REPEAT_WINDOW_MS && memcmp(packet.data(), this->last_frame_, FRAME_BYTES) == 0)
    return;

  ESP_LOGD(TAG, "Raw: %s, %.0f dBm, offset %.1f kHz", format_hex_pretty(packet.data(), FRAME_BYTES).c_str(), rssi,
           freq_offset / 1000.0f);

  Reading r;
  switch (decode(packet.data(), r)) {
    case Result::OTHER_DEVICE:
      ESP_LOGD(TAG, "Noise or other device, ignored");
      return;
    case Result::BAD_CHECKSUM:
      ESP_LOGD(TAG, "Checksum mismatch, packet dropped");
      return;
    case Result::BAD_COUNTER:
      ESP_LOGD(TAG, "Transmit counter mismatch, packet dropped");
      return;
    case Result::OK:
      break;
  }
  memcpy(this->last_frame_, packet.data(), FRAME_BYTES);
  this->last_frame_ms_ = now;

  if (this->station_id_ != 0 && r.station_id != this->station_id_) {
    ESP_LOGI(TAG, "Station ID 0x%04X, other station, ignored", r.station_id);
    return;
  }

  ESP_LOGI(TAG, "Station ID 0x%04X, %.0f dBm, LQI %u", r.station_id, rssi, lqi);
  ESP_LOGI(TAG, "%.1f °C, %.0f %%, wind %.1f km/h, gust %.1f km/h, %.0f°, rain %.1f mm, UV %.0f, %.0f lx%s",
           r.temperature, r.humidity, r.wind_speed, r.wind_gust, r.wind_direction, r.rain, r.uv_index, r.illuminance,
           r.battery_low ? ", battery low" : "");

  if (this->rain_filter_) {
    // A new ID means a restarted or different station with its own rain counter
    if (r.station_id != this->rain_station_)
      this->rain_guard_.reset();
    this->rain_station_ = r.station_id;
    if (!this->rain_guard_.accept(r.rain)) {
      ESP_LOGW(TAG, "Rain total dropped to %.1f mm, waiting for confirmation", r.rain);
      r.rain = NAN;
    }
  }
  if (this->illuminance_filter_ && !std::isnan(r.uv_index) && !illuminance_plausible(r.uv_index, r.illuminance)) {
    ESP_LOGW(TAG, "%.0f lx does not match UV index %.0f, skipped", r.illuminance, r.uv_index);
    r.illuminance = NAN;
  }

  publish_value(this->temperature_, r.temperature);
  publish_value(this->humidity_, r.humidity);
  publish_value(this->wind_speed_, r.wind_speed);
  publish_value(this->wind_gust_, r.wind_gust);
  publish_value(this->wind_direction_, r.wind_direction);
  publish_value(this->rain_, r.rain);
  publish_value(this->uv_index_, r.uv_index);
  publish_value(this->illuminance_, r.illuminance);
  publish_value(this->rssi_, rssi);
  publish_value(this->frequency_offset_, freq_offset / 1000.0f);
  publish_value(this->link_quality_, lqi);
  if (this->battery_low_ != nullptr)
    this->battery_low_->publish_state(r.battery_low);
}

}  // namespace vevor7in1_decoder
}  // namespace esphome
