# ESP32 按钮发信器

[开发文档](../../README.md) · **简体中文** / [English](README.en.md)

按下实体按钮，让 ESP32 通过 HTTPS 向一位好友发送文本。设备接入使用[个人账户 API](../../account-api.md#把讯息接到设备上)。

## 准备开发板

1. 选择支持 Wi-Fi 的 ESP32 和一个按钮。以经典 ESP32 为例，按钮两端分别接 GPIO23 和 GND，在固件中启用内部上拉并处理按键抖动。其他型号请按引脚表选择可用的 GPIO。
2. [登录讯息](https://soonshe.com/login/)，确认收件人已是好友。在「设置 → 个人账户 API → 创建密钥」为这块板单独生成密钥。将密钥和 Wi-Fi 凭据保存在设备本地，避免输出到串口或分享带有凭据的固件。
3. 在固件中连接 Wi-Fi、同步时钟并开启 HTTPS 证书校验。使用 `https://soonshe.com/api/v1` 作为服务地址。

## 连接与发信

- 首次使用时生成随机设备标识并持久化，每次请求都发送 `X-Soonshe-Device-ID` 和 `Authorization: Bearer <API Key>`。同一账号的网页和设备最多共用 [5 个名额](../../account-api.md#设备名额)。
- 先用 `GET /device` 核对发信账号。按下按钮时调用 `POST /device/messages`，在 JSON 中填写好友的 `recipient_account_id`、消息正文 `body` 和本次按键的唯一标识 `client_id`。HTTP `201` 表示发送成功。
- 网络超时后重试同一条消息时沿用原 `client_id`，下一次按键再换新值。旧版绑定收件人的设备密钥仍可使用。

## 调试

| 状态码 | 建议操作 |
| --- | --- |
| `400` | 核对好友 ID、正文和设备标识长度。 |
| `401` | 核对密钥是否正确、仍然有效。 |
| `403` | 查看错误信息。若设备名额已满，先退出闲置的网页会话或撤销不用的密钥。 |
| `409` | 确认双方仍是好友。 |

设备丢失时，在网页设置中撤销对应密钥。更多说明见 [ESP-IDF HTTP Client](https://docs.espressif.com/projects/esp-idf/en/v5.5/esp32/api-reference/protocols/esp_http_client.html) 和 [ESP-IDF 系统时间](https://docs.espressif.com/projects/esp-idf/en/v5.5/esp32/api-reference/system/system_time.html)。
