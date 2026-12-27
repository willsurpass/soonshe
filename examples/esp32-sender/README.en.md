# Send a message with an ESP32 button

[Developer guides](../../README.en.md) · [简体中文](README.md) / **English**

Use a physical button to send a text message to a friend over HTTPS with the [Account API](../../account-api.en.md#connect-a-device).

## Prepare the board

1. Choose a Wi-Fi capable ESP32 and a push button. On a classic ESP32, connect the button between GPIO23 and GND, enable the internal pull-up and debounce the input. Check the pinout before choosing a GPIO on other boards.
2. [Sign in to soonshe](https://soonshe.com/login/) and make sure the recipient is a friend. Under **Settings → Account API → Create key**, issue a separate key for this board. Store it and the Wi-Fi credentials locally. Keep them out of serial logs and shared firmware.
3. Connect to Wi-Fi, sync the clock and enable HTTPS certificate verification. Use `https://soonshe.com/api/v1` as the base URL.

## Connect and send

- Generate and save a random device ID on first use. Send `X-Soonshe-Device-ID` and `Authorization: Bearer <API key>` on each request. The web app and connected devices share [five slots per account](../../account-api.en.md#device-limit).
- Verify the sender with `GET /device`. On each press, call `POST /device/messages` with the friend's `recipient_account_id`, text `body` and a unique `client_id` in the JSON body. HTTP `201` indicates success.
- Reuse the same `client_id` when retrying after a timeout. Choose a new value for each new button press. Legacy keys bound to a recipient still work.

## Troubleshooting

| Status | What to check |
| --- | --- |
| `400` | Verify the recipient ID, message body and device ID length. |
| `401` | Check that the key is correct and active. |
| `403` | Read the error message. If all slots are in use, sign out of another browser or revoke an unused key. |
| `409` | Confirm that the recipient is still a friend. |

If you lose the board, revoke its key in the web app. See [ESP-IDF HTTP Client](https://docs.espressif.com/projects/esp-idf/en/v5.5/esp32/api-reference/protocols/esp_http_client.html) and [ESP-IDF System Time](https://docs.espressif.com/projects/esp-idf/en/v5.5/esp32/api-reference/system/system_time.html).
