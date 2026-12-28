# ESP32 按钮发信器

[开发文档](../../README.md) · **简体中文** / [English](README.en.md)

按下实体按钮，让 ESP32 通过 HTTPS 向一位好友发送文本。设备接入使用[个人账户 API](../../account-api.md#把讯息接到设备上)。

公网服务要求 TLS 1.2 或更高版本。ESP-IDF 5.5 支持 TLS 1.2，请保留证书验证并在发送前同步时间。

## 准备开发板

1. 选择支持 Wi-Fi 的 ESP32 和一个按钮。以经典 ESP32 为例，按钮两端分别接 GPIO23 和 GND，在固件中启用内部上拉并处理按键抖动。其他型号请按引脚表选择可用的 GPIO。
2. [登录讯息](https://soonshe.com/login/)，确认收件人已是好友。在「设置 → 个人账户 API → 创建密钥」为这块板单独生成密钥。将密钥和 Wi-Fi 凭据保存在设备本地，避免输出到串口或分享带有凭据的固件。
3. 在 ESP-IDF 5.5 环境中打开 `examples/esp32-sender`，将 [main/device_config.h.example](main/device_config.h.example) 复制为 `main/device_config.h`。只在本地副本里填写 Wi-Fi 名称、密码、API Key 和好友账号 ID。请保留空白模板，切勿提交真实配置或固件。

## 构建与烧录

将串口路径换成开发板的实际端口，在示例目录运行以下命令。

```sh
idf.py set-target esp32
idf.py build
idf.py -p /dev/cu.usbserial-0001 flash monitor
```

看到 `Ready` 后按一下按钮。[示例程序](main/sender.c) 在同步时钟后通过 HTTPS 调用 `POST /device/messages`，返回 HTTP `201` 时串口会显示 `Message accepted`。网络超时后重试会沿用同一个 `client_id`，避免重复发送。

网页和设备共用 [5 个登录名额](../../account-api.md#设备名额)。第 6 台设备登录成功时，最早登录的设备会自动退出。本示例使用 API Key 和 `User-Agent` 识别设备，请为每块开发板单独创建密钥。自行扩展固件时，可为每块板保存一个随机标识，通过 `X-Soonshe-Device-ID` 随每次请求发送。

## 调试

| 状态码 | 建议操作 |
| --- | --- |
| `400` | 核对好友 ID、正文和设备标识长度。 |
| `401` | 检查密钥和设备登录状态。若设备被挤下线，请停止自动重试，按[设备名额说明](../../account-api.md#设备名额)手动重新登录。 |
| `403` | 检查该密钥是否允许访问此接口。 |
| `409` | 确认双方仍是好友。 |

设备丢失时，在网页设置中撤销对应密钥。更多说明见 [ESP-IDF HTTP Client](https://docs.espressif.com/projects/esp-idf/en/v5.5/esp32/api-reference/protocols/esp_http_client.html) 和 [ESP-IDF 系统时间](https://docs.espressif.com/projects/esp-idf/en/v5.5/esp32/api-reference/system/system_time.html)。
