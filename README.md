# Vevor 7-in-1 AWEKAS Gateway

Send the readings of a Vevor 7-in-1 weather station to AWEKAS with an ESP32 and ESPHome.

The Vevor display only uploads to Weather Underground and Weathercloud. This configuration receives the outdoor sensor by radio and sends the readings directly from the ESP32 to [AWEKAS](https://www.awekas.at/). Home Assistant is supported but not required.

```
Vevor outdoor sensor --868 MHz--> CC1101 + ESP32-C3 --HTTPS--> AWEKAS
```

## What you need

- Vevor 7-in-1 weather station
- ESP32-C3, CC1101 (868 MHz) and BME280 (I2C address 0x76)
- ESPHome 2026.8 or newer
- An AWEKAS account

## Wiring

| CC1101 | ESP32-C3 |
|---|---|
| VCC | 3V3 |
| GND | GND |
| SCK | GPIO4 |
| MISO | GPIO5 |
| MOSI | GPIO2 |
| CSN | GPIO10 |
| GDO0 | GPIO1 |

| BME280 | ESP32-C3 |
|---|---|
| VCC | 3V3 |
| GND | GND |
| SDA | GPIO8 |
| SCL | GPIO6 |

## Setup

1. Register at AWEKAS and select **WU Fastlink** as the data transmission type of your station.
2. Copy the lines from [`secrets.yaml.example`](secrets.yaml.example) to your `secrets.yaml` and fill in your values. `awekas_user` is your user name, not the station number. Choose your own `fallback_password` (8 to 63 characters) and `ota_password`.
3. Open [`vevor-awekas.yml`](vevor-awekas.yml) and set `altitude_m` to the height of your BME280 above sea level in metres. With `-1`, air pressure is not sent.
4. Flash the ESP32 and open the log.
5. Note your station ID from the `[vevor_decoder]` lines, for example `[1A2B]`, and set it as `sensor_id: 0x1A2B`. This keeps a neighbour's station out of your data. The ID can change after a battery change.

## Expected log messages

| Message | Meaning |
|---|---|
| `[vevor_decoder] [1A2B] T=... H=...` | The station is being received |
| `[awekas] Server answered with HTTP 200` | AWEKAS answered; check the values on your station page |
| `[awekas] Upload failed` | The upload did not succeed; check internet access |
| No `[awekas]` message | No valid time yet, or no telegram within the last 6 minutes |

## Transmitted values

Temperature, dew point, humidity, wind speed, wind gust, wind direction, daily rainfall, UV index, solar radiation (estimated from illuminance) and air pressure (reduced to sea level).

Daily rainfall is counted on the ESP32 and starts at zero on the day of the first flash.

The wind gust is the strongest gust since the last successful upload.

The day changes at midnight in the time zone set under `time:` (default `Europe/Berlin`). Change it if you live elsewhere.

## Notes

- AWEKAS asks for at least 60 seconds between uploads. The default is `upload_interval: 5min`.
- The login is sent encrypted (HTTPS). It is still readable inside the compiled firmware, so never share your `.bin` file or your `secrets.yaml`.
- Use a password that you do not use anywhere else.
- `fallback_password` protects the WiFi network that the ESP32 opens when it cannot reach yours. `ota_password` protects firmware updates from ESPHome. If you used an earlier version, add both to your `secrets.yaml` before the next flash.

## Files

| File | Purpose |
|---|---|
| `vevor-awekas.yml` | ESPHome configuration |
| `secrets.yaml.example` | Template for your login data |
| `components/vevor_decoder/` | Decoder for the Vevor radio telegrams |

ESPHome downloads the decoder from this repository automatically. You only need the configuration and your own `secrets.yaml`.

## Credits

The Vevor decoder in `components/vevor_decoder` is taken unchanged from [esphome-vevor-7in1](https://github.com/parrel/esphome-vevor-7in1) by Parrel (MIT, see its [license](components/vevor_decoder/LICENSE)). The configuration also builds on the [rtl_433](https://github.com/merbanan/rtl_433) project.

## License

[MIT](LICENSE). The decoder has its own [MIT license](components/vevor_decoder/LICENSE).
