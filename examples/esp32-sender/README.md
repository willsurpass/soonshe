# ESP32 按钮发信器

按一下按钮，ESP32 通过 HTTPS 把一条文本发到讯息的指定好友会话。收件人在生成设备密钥时选定。

## 接上开发板

1. 准备支持 Wi-Fi 的 ESP32 开发板、按钮和 2.4 GHz Wi-Fi。示例以经典 ESP32 的 GPIO23 为默认输入。按钮两端分别接 GPIO23 和 GND，程序使用内部上拉。使用其他芯片或开发板时，按引脚表换到支持内部上拉的空闲 GPIO。
2. 在「设置 → 使用模式」启用专业模式。在「个人账户 API → 申请密钥」选择设备密钥，指定一位已添加的好友。
3. 激活 ESP-IDF 5.5 环境。第一次设置时，将 `main/device_config.h.example` 复制为 `main/device_config.h`。在本机填入 Wi-Fi、设备密钥和可访问的 HTTPS API 地址。API 地址包含 `/api/v1`，结尾省略斜杠。
4. 在本示例目录运行构建和烧录命令。把串口路径换成自己的开发板端口。

```sh
idf.py set-target esp32
idf.py build
idf.py -p /dev/cu.usbserial-0001 flash monitor
```

烧录后，等待串口输出 `Ready`，按一下按钮。返回 HTTP `201` 后，指定好友的会话会收到消息。

## 调试

- HTTP `401` 表示密钥无效、已撤销或账号已退出专业模式。HTTP `403` 表示填入的密钥类型与设备接口不符。
- HTTP `409` 时，检查绑定好友是否仍在好友列表。网络超时后的自动重试使用同一个 `client_id`，服务端用它避免重复发信。
- ESP32 需要能够访问 HTTPS 服务并同步时钟。电脑的 `127.0.0.1` 对 ESP32 无法使用。示例用 ESP-IDF 证书包校验证书。
- 配置文件中的凭据会进入固件。保留在自己的开发环境，勿分享包含真实凭据的配置文件和固件。设备丢失时，在讯息设置中撤销该设备的密钥。

SDK 参考 [ESP-IDF HTTP Client](https://docs.espressif.com/projects/esp-idf/en/v5.5/esp32/api-reference/protocols/esp_http_client.html) 和 [ESP-IDF 系统时间](https://docs.espressif.com/projects/esp-idf/en/v5.5/esp32/api-reference/system/system_time.html)。
