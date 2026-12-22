# Send a message with an ESP32 button

[Developer guides](../../README.en.md) · [简体中文](README.md) / **English**

Press a physical button to send a text message over HTTPS to a friend on soonshe. The recipient’s account ID comes from the device configuration.

## Wire and flash the board

1. Use a Wi-Fi capable ESP32 board, a push button and a 2.4 GHz Wi-Fi network. On a classic ESP32, connect the button between GPIO23 and GND. The example enables the internal pull-up resistor. For another board, check its pinout and choose an available GPIO with an internal pull-up.
2. [Sign in to soonshe](https://soonshe.com/login/) and go to **Settings → Account API → Create key**. Create a key for this device and [test the connection](../../README.en.md#test-your-connection) before flashing.
3. Activate ESP-IDF 5.5. On first setup, copy [`main/device_config.h.example`](main/device_config.h.example) to `main/device_config.h`. Fill in the Wi-Fi credentials, `SOONSHE_API_KEY`, `SOONSHE_RECIPIENT_ACCOUNT_ID` and a reachable HTTPS base URL. The recipient must already be a friend. The URL should end in `/api/v1` without a trailing slash.
4. Run the following commands in this example directory. Replace the serial port with your board’s port.

```sh
idf.py set-target esp32
idf.py build
idf.py -p /dev/cu.usbserial-0001 flash monitor
```

Wait for `Ready` in the serial monitor and press the button. HTTP `201` confirms that the message reached the conversation.

## Troubleshooting

- For HTTP `400`, check the recipient’s account ID. HTTP `401` means the key is invalid, revoked or disabled.
- For HTTP `409`, check that the recipient is still a friend. If they appear under **People who removed me**, reconnect before sending. After a network timeout the device retries with the same `client_id` so the server can prevent duplicate messages.
- Legacy keys with a fixed recipient still work with `SOONSHE_DEVICE_KEY`. Leave the recipient field empty when using one.
- The board needs access to the HTTPS service and a synchronized clock. On the ESP32, `127.0.0.1` refers to the board itself. The example verifies server certificates with the ESP-IDF certificate bundle.
- The firmware includes your credentials. Keep the filled-in configuration file and firmware private. If you lose the device, revoke its key in soonshe settings.

See the ESP-IDF documentation for the [HTTP client](https://docs.espressif.com/projects/esp-idf/en/v5.5/esp32/api-reference/protocols/esp_http_client.html) and [system time](https://docs.espressif.com/projects/esp-idf/en/v5.5/esp32/api-reference/system/system_time.html).
