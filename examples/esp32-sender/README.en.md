# Send a message with an ESP32 button

[Developer guides](../../README.en.md) · [简体中文](README.md) / **English**

Use a physical button to send a text message to a friend over HTTPS with the [Account API](../../account-api.en.md#connect-a-device).

The public endpoint requires TLS 1.2 or later. ESP-IDF 5.5 supports TLS 1.2. Keep certificate verification enabled and synchronize the clock before sending.

## Prepare the board

1. Choose a Wi-Fi capable ESP32 and a push button. On a classic ESP32, connect the button between GPIO23 and GND, enable the internal pull-up and debounce the input. Check the pinout before choosing a GPIO on other boards.
2. [Sign in to soonshe](https://soonshe.com/login/) and make sure the recipient is a friend. Under **Settings → Account API → Create key**, issue a separate key for this board. Store it and the Wi-Fi credentials locally. Keep them out of serial logs and shared firmware.
3. Activate ESP-IDF 5.5 and open `examples/esp32-sender`. Copy [main/device_config.h.example](main/device_config.h.example) to `main/device_config.h`. Enter your Wi-Fi credentials, API key and friend's account ID only in the local copy. Keep the template blank and keep the local configuration and firmware out of Git.

## Build and flash

Run these commands from the example directory, replacing the serial port with your board's port.

```sh
idf.py set-target esp32
idf.py build
idf.py -p /dev/cu.usbserial-0001 flash monitor
```

Press the button after the serial monitor shows `Ready`. The [sender](main/sender.c) syncs the clock, calls `POST /device/messages` over HTTPS and prints `Message accepted` on HTTP `201`. Retries after a timeout reuse the same `client_id` to prevent duplicate messages.

The web app and connected devices share [five slots per account](../../account-api.en.md#device-limit). A sixth sign-in signs out the device that signed in first. This example relies on the API key and `User-Agent`, so use a separate key for each board. Custom firmware can store a random ID per board and send it as `X-Soonshe-Device-ID` on every request.

## Troubleshooting

| Status | What to check |
| --- | --- |
| `400` | Verify the recipient ID, message body and device ID length. |
| `401` | Check the key and device session. If signed out, stop automatic retries and [sign in again manually](../../account-api.en.md#device-limit). |
| `403` | Check whether the key has access to this endpoint. |
| `409` | Confirm that the recipient is still a friend. |

If you lose the board, revoke its key in the web app. See [ESP-IDF HTTP Client](https://docs.espressif.com/projects/esp-idf/en/v5.5/esp32/api-reference/protocols/esp_http_client.html) and [ESP-IDF System Time](https://docs.espressif.com/projects/esp-idf/en/v5.5/esp32/api-reference/system/system_time.html).
