# 讯息 soonshe

这是讯息 soonshe 的产品介绍与开发文档仓库，不包含项目完整源码。讯息是一款支持一对一私聊的网页版通讯服务，提供账户 API 和机器人 API。

用一把 API Key 和这份文档，就可以让 AI Agent 帮你做自己的讯息客户端。网页、桌面程序和 ESP32 都可以使用同一套 HTTPS API。

官方网页端提供完整功能。自定义客户端和设备使用同一种 API Key，可用能力见本仓库的 OpenAPI。

## 准备两样东西

1. **一把 API Key。** 在 `/login/` 登录讯息，进入 `/app/` 聊天界面。在「设置 → 个人账户 API → 创建密钥」填入名称并生成。网页定制客户端和联网设备可使用同一把密钥。
2. **这份文档的仓库链接。** 官方网页的「API 文档」会打开本仓库。将链接提供给有仓库访问权限的 Agent，让它先读 [OpenAPI](./openapi.json)，再按你希望的样式或设备规格编写客户端。

把真实密钥填进客户端的本地配置，或者通过开发环境的密钥功能提供给 Agent。命令行例子使用 `SOONSHE_API_KEY` 环境变量。对外分发客户端时，由使用者各自配置密钥。每把密钥只完整显示一次，可以在网页端单独撤销。

### 注册邮箱

官方网页注册只接受以下邮箱后缀，域名按完整匹配，发验证码和提交注册时都会校验。

- `gmail.com`
- `outlook.com`、`hotmail.com`、`live.com`
- `yahoo.com`
- `icloud.com`、`me.com`、`mac.com`
- `aol.com`
- `proton.me`、`protonmail.com`、`pm.me`
- `qq.com`、`foxmail.com`
- `163.com`、`126.com`、`yeah.net`、`188.com`

## 让 Agent 开始

```text
请阅读我提供的开发文档仓库，按 openapi.json 给我做一个自己的讯息客户端。
从本地环境变量 SOONSHE_API_KEY 读取 API Key。先请求 GET /me 验证连接，再实现我要的功能。
开发测试时用模拟消息验证界面和错误状态。
```

## 连接 API

规划中的正式地址为 `https://soonshe.com/api/v1`，上线后使用。本机验收可使用 `http://127.0.0.1:8080/api/v1`。发送 JSON 请求时带上 `Content-Type: application/json`，身份验证使用 `Authorization: Bearer <API Key>`。

```sh
SOONSHE_API_BASE='http://127.0.0.1:8080/api/v1'
curl --fail-with-body \
  -H "Authorization: Bearer ${SOONSHE_API_KEY:?请先设置 SOONSHE_API_KEY}" \
  "$SOONSHE_API_BASE/me"
```

### 自己做客户端

自定义客户端可以自行设计界面。若希望和官方网页统一，主题色可参考青色 `#08D9D6`、炭黑 `#252A34`、粉红 `#FF2E63` 和浅灰 `#EAEAEA`。

| 想做什么 | 从哪里开始 |
| --- | --- |
| 显示自己的账号、昵称和隐私选项 | `GET /me`、`PATCH /me` |
| 按账号 ID 查找和添加好友 | `GET /contacts/lookup?q=账号ID`、`POST /contacts` |
| 查看和接受好友申请 | `GET /contacts`、`PATCH /contacts/{id}` |
| 列出会话和未读数 | `GET /conversations` |
| 加载新消息、翻旧消息或搜索 | `GET /conversations/{id}/messages`，可传 `after`、`before` 或 `q` |
| 发文本或 Emoji | `POST /conversations/{id}/messages` |
| 更新已读、在线和正在输入状态 | `POST /conversations/{id}/read`、`POST /presence`、`POST /conversations/{id}/typing` |
| 使用自己的云端模型机器人 | `/provider-bots` 和 `/provider-bots/{id}/messages` |

好友的数字 `id` 用于接口路径，公开 `account_id` 用于好友搜索和发送好友请求。账户邮箱仅可从自己的 `GET /me` 读取。消息按数字 `id` 升序返回，时间戳是 Unix 秒。接收增量消息时，用最后收到的消息 ID 调用 `?after=ID`。如果连续返回满页，继续请求，直到该页少于 80 条。

收到的申请显示为 `incoming`，发出的申请显示为 `outgoing`。接收方用 `PATCH /contacts/{id}` 接受后，关系变为 `friend`，双方可以发信。

设置 `searchable_by_id: false` 后，按账号 ID 查找或发送新好友请求会返回 404。已有好友关系及消息接口照常使用。

`GET /me` 的 `chat_colors.dark` 和 `chat_colors.light` 分别返回深色和浅色配色。字段 `background`、`incoming`、`outgoing`、`time` 和 `date` 依次对应聊天背景、收到的气泡、发出的气泡、消息时间和居中日期。`glass` 对应聊天顶部和消息输入长条共用的实色填充，`inbox_bar` 对应搜索会话长条的独立颜色。用 `PATCH /me` 更新时只提交要改的颜色，格式为 `#RRGGBB`。提交空字符串可恢复对应颜色的默认值。

旧字段 `composer_bar`、`header_bar` 和 `search_bar` 是 `glass` 的兼容别名。旧配色在拆分时会把原先的共用颜色作为搜索会话长条的初始值。修改 `glass` 只会更新聊天顶部和消息输入长条，修改 `inbox_bar` 则只会更新搜索会话长条。

`GET /me` 返回账号的界面语言 `interface_language`，空字符串表示账号尚未选择，可使用设备的语言设置。用 `PATCH /me` 提交 `zh-CN` 或 `en` 可更新账号的语言。主题偏好 `theme_mode` 可设为 `system`、`light` 或 `dark`。空字符串表示账号尚未设置主题，有效主题默认跟随系统。

`chat_font_size` 是按账号同步的聊天气泡字号，单位为像素，默认 14。用 `PATCH /me` 提交 12 至 24 的整数可调整。

`profile_name_color` 对应头像下方昵称和账号 ID 共用的颜色。用 `PATCH /me` 提交 `#RRGGBB` 颜色或空字符串恢复默认。已添加的好友可从 `GET /contacts` 和 `GET /conversations` 读取该颜色。

`GET /me` 和 `PATCH /me` 支持账号时区 `time_zone` 及后缀开关 `show_time_zone`。时区接受固定偏移量（如 `UTC+8`、`UTC-5`、`UTC+5:30`）或 IANA 名称。固定偏移量的范围为 `UTC-12` 至 `UTC+14`，空字符串表示跟随设备。官方网页把所有消息的时间换算为查看者的时区。开关默认开启。

直聊、模型机器人和设备发信的 `sent_at` 由服务端生成，单位是 Unix 秒。发送时可传 `time_zone` 记录本次发送使用的时区。省略时使用账号已选的时区，账号也未设置时则省略消息的时区字段。修改账号时区后，新消息使用新时区，已有消息保留发送时保存的时区。以同一个 `client_id` 重试成功发送的消息时，返回原有记录。

在官方网页修改账号 ID、邮箱或密码后，现有 API Key 都会失效。请在官方网页重新申请，并更新自定义客户端或设备的配置。

发送消息的请求体可以是 `{"body":"你好 👋","client_id":"你的随机消息标识"}`。一条消息最多 4,000 个 Unicode 字符。为每条消息生成新的 `client_id`，重试同一条消息时沿用原来的 `client_id` 和发送内容。

模型机器人的 `stream_reply` 可在创建或编辑时设置。开启后，给消息请求添加 `Accept: application/x-ndjson` 可逐行接收 `{"delta":"…"}`，最终接收包含 `turn` 的记录。异常中断会返回 `error`。只保存完成的回复。

## 本机机器人 API

在「列表 → 新建机器人 → 导出机器人 API Key」复制生成的密钥。在网桥的启动环境中设置 `XUNXI_ROBOT_TOKEN` 为同一把密钥，`XUNXI_WEB_ORIGIN` 为讯息网页的来源。网桥默认监听 `127.0.0.1:8788`，可用 `XUNXI_ROBOT_ADDR` 指定其他回环端口。项目工作区可用 `go run ./cmd/robot` 启动网桥。

本机程序发请求时设置 `Authorization: Bearer <机器人 API Key>`，请求体为 JSON。

| 接口 | 请求体与行为 |
| --- | --- |
| `POST /bot/getUpdates` | `{"offset":0,"timeout":20}`，返回最多 50 条传给机器人的新讯息。后续请求用最后处理的 `update_id` 作为 offset |
| `POST /bot/sendMessage` | `{"chat_id":"从更新取得","text":"你好","client_id":"回复的唯一标识"}`，发送文本到指定本机会话 |

网页开启「流式回复」后，使用同一 `client_id` 多次调用 `sendMessage`。每个中间分段使用 `"partial":true` 和当前累计文本。最后一次请求使用 `"partial":false` 和完整文本。密钥、配置和本机对话保存在用户设备上。

### 把讯息接到设备上

设备通过 `GET /device` 核对发信账号，再调用 `POST /device/messages` 发送。使用同一个 `SOONSHE_API_KEY`。请求体里的 `recipient_account_id` 是已添加好友的账号 ID。

```sh
curl --fail-with-body \
  -H "Authorization: Bearer ${SOONSHE_API_KEY:?请先配置 API Key}" \
  -H 'Content-Type: application/json' \
  -d '{"recipient_account_id":"friend7","body":"设备在线","client_id":"esp32-唯一消息标识"}' \
  "$SOONSHE_API_BASE/device/messages"
```

已有的旧版设备密钥保留固定收件人，发送时省略 `recipient_account_id`，核对时 `GET /device` 返回绑定的 `recipient`。

已经准备好一个可编译的例子，按下按钮就发一条消息。[ESP32 按钮发信器](./examples/esp32-sender/README.md)

### 返回状态

| HTTP | 含义 |
| --- | --- |
| `200` | 读取或更新成功 |
| `201` | 创建或发送成功，重试已接受的消息也会返回成功 |
| `204` | 操作成功，无响应体 |
| `400` | 检查请求格式、参数和消息长度 |
| `401` | 密钥缺失、无效、已撤销或已停用 |
| `403` | 该类型的密钥无法调用此接口 |
| `404` | 记录不存在，或当前账号不可访问 |
| `409` | 会话已不可用，或相同 `client_id` 对应了另一条内容 |
| `429` | 请求太频繁，延迟后再试 |

错误体包含 `error` 字段。完整请求与响应结构见 [OpenAPI](./openapi.json)。
