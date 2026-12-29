# Vevor 7-in-1 AWEKAS Gateway

Send the readings of a Vevor 7-in-1 weather station to AWEKAS with an ESP32 and ESPHome.

The Vevor display only uploads to Weather Underground and Weathercloud. This configuration receives the outdoor sensor by radio and sends the readings directly from the ESP32 to [AWEKAS](https://www.awekas.at/). Air pressure can optionally be measured and transmitted using a suitable sensor (e.g. BME280) connected to the ESP32. Home Assistant is supported but not required.

```
Vevor outdoor sensor (868 MHz) -> CC1101/BME280+ESP32-C3 -> AWEKAS
```

## What you need

- Vevor 7-in-1 weather station
- ESP32-C3 and CC1101 (868 MHz)
- Optional: BME280 (I2C address 0x76) for the air pressure, not needed for `vevor-awekas-basic.yml`
- ESPHome 2026.9 or newer
- An AWEKAS account

## Choose your version

| | [`vevor-awekas-basic.yml`](esphome/vevor-awekas-basic.yml) | [`vevor-awekas-bme280.yml`](esphome/vevor-awekas-bme280.yml) | [`vevor-awekas-full.yml`](esphome/vevor-awekas-full.yml) |
|:---|:---:|:---:|:---:|
| Values of the outdoor station | yes | yes | yes |
| BME280 (indoor values, air pressure) | no | yes | yes |
| Dew point | no | no | yes |
| Rain in Home Assistant | total | total | total and daily |
| Rain sent to AWEKAS | total and daily | total and daily | total and daily |
| Web page of the ESP32 | no | yes | yes |

`vevor-awekas-basic.yml` needs no BME280 and no station height, so skip step 3 of the setup. It has no web page, so the upload can only be paused in Home Assistant.

If you do not want the indoor values, comment out or delete the blocks `temperature:` and `humidity:` under `platform: bme280_i2c` in `vevor-awekas-bme280.yml`. Keep the `pressure:` block, the air pressure works without them. Do not do this in `vevor-awekas-full.yml`, because the indoor dew point is calculated from these values.

The sections below describe `vevor-awekas-full.yml`. The other versions leave out the functions marked with "no" in the table.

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
2. Copy the lines from [`secrets.yaml.example`](esphome/secrets.yaml.example) to your `secrets.yaml` and fill in your values. `awekas_user` is your user name, not the station number.
3. **Set your station height:** open your configuration and change `altitude_m`, see [Set your station height](#set-your-station-height). Otherwise the air pressure on AWEKAS is wrong.
4. Flash the ESP32 and open the log.
5. Note your station ID from the `[vevor7in1]` lines, for example `Station ID 0x1A2B`, and set it as `station_id: 0x1A2B`. This keeps a neighbour's station out of your data. The ID can change after a battery change.

## Update from a version with `ota_password`

Firmware updates over WiFi are now encrypted with your `weatherstation__encryption_key` instead of being protected by a password. If your ESP32 still runs a version with `ota_password`, updating it over WiFi takes two steps:

1. Keep your old YAML with `password: !secret ota_password` and install it once more with ESPHome 2026.9.0 or newer. The log then shows `Encryption: offered, plaintext accepted`.
2. Switch to the new YAML and install it. The log then shows `Encryption: required`. After that you can delete `ota_password` from your secrets if no other device uses it.

If you flash via USB, you can install the new YAML directly.

## Set your station height

AWEKAS receives the air pressure reduced to sea level. For this, the ESP32 needs the height of your BME280 above sea level in metres:

```yaml
substitutions:
  altitude_m: "250"   # your height in metres
```

- The default is `0`. The pressure is then sent as measured, which is only correct at sea level. It is about 1 hPa too low for every 8 metres of height, so about 30 hPa at 250 m.
- You can find your height on a topographic map or in a map app. Add the floor if the BME280 is upstairs, about 3 metres each.
- To check it, compare the air pressure on your AWEKAS station page with a weather station nearby. The values should differ by only a few hPa.
- With `-1`, no air pressure is sent.

The sensor "Air Pressure" in Home Assistant always shows the measured value without this conversion.

## Expected log messages

| Message | Meaning |
|---|---|
| `[vevor7in1] Station ID 0x1A2B ...` | The station is being received |
| `[awekas] Server answered with HTTP 200` | AWEKAS answered; check the values on your station page |
| `[awekas] Upload on, values: ...` | These values are being sent, your login data is not shown |
| `[awekas] Upload off, values: ...` | The upload is paused, see [Pause the upload](#pause-the-upload) |
| `[awekas] Upload failed` | The upload did not succeed; check internet access |
| No `[awekas]` message | No valid time yet, or no telegram within the last 6 minutes |

## Pause the upload

The switch **AWEKAS Upload** is on after the first flash. Turn it off in Home Assistant or on the web page of the ESP32 to pause the upload. Reception continues, and the values are still written to the log. The ESP32 remembers the position after a restart, so do not forget to turn it on again.

## Transmitted values

Temperature, dew point, humidity, wind speed, wind gust, wind direction, daily rainfall, total rain, UV index, solar radiation (estimated from illuminance) and air pressure (reduced to sea level).

Daily rainfall is counted on the ESP32 and starts at zero on the day of the first flash.

The wind gust is the strongest gust since the last successful upload.

The day changes at midnight in the time zone set under `time:` (default `Europe/Berlin`). Change it if you live elsewhere.

## Notes

- If the log shows `RX FIFO overflow` about every 20 seconds, the CC1101 is not read reliably. Keep `data_rate: 200kHz`, use short wires and check MISO, CSN, 3V3 and GND.
- If telegrams are often missing, place the antenna upright and away from cables and metal, or move the receiver closer to a window.
- AWEKAS asks for at least 60 seconds between uploads. The default is `upload_interval: 90s`.
- The login is sent encrypted (HTTPS). It is still readable inside the compiled firmware, so never share your `.bin` file or your `secrets.yaml`.
- The output of `esphome config` shows your AWEKAS user name and password in plain text. Remove them before you post this output, for example in a GitHub issue.
- Use a password that you do not use anywhere else.
- `ota_password` is no longer used. If you used an earlier version, see [Update from a version with `ota_password`](#update-from-a-version-with-ota_password) before the next flash.
- The secret `wetterstation__encryption_key` is now called `weatherstation__encryption_key`. If you used an earlier version, rename it in your `secrets.yaml` and keep the key itself.
- If you change your WiFi name or password, flash the ESP32 again via USB.

## Files

| File | Purpose |
|---|---|
| `esphome/vevor-awekas-basic.yml` | Basic ESPHome configuration, outdoor station only |
| `esphome/vevor-awekas-bme280.yml` | ESPHome configuration with BME280 and web page |
| `esphome/vevor-awekas-full.yml` | Full ESPHome configuration with BME280, dew point, daily rainfall and web page |
| `esphome/secrets.yaml.example` | Template for your login data |
| `components/vevor7in1_decoder/` | Decoder for the Vevor radio telegrams |

ESPHome downloads the decoder from this repository automatically. The line `ref: v1.0.0` in the configuration sets which version is used, so later changes in this repository do not affect your build. You only need the configuration and your own `secrets.yaml`.

## Credits

The Vevor decoder in `components/vevor7in1_decoder` is ported from [`vevor_7in1.c`](https://github.com/merbanan/rtl_433/blob/master/src/devices/vevor_7in1.c) of the [rtl_433](https://github.com/merbanan/rtl_433) project.

## License

[MIT](LICENSE), except for the decoder: `components/vevor7in1_decoder` is licensed under [GPL-2.0-or-later](components/vevor7in1_decoder/COPYING), like rtl_433.
