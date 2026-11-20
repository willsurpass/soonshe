# 独立机器人 Bot API

这份文档用于编写以独立机器人身份运行的程序。用于定制个人客户端的接口见 [个人账户 API](account-api.md)。

在官网创建独立机器人，在会话详情查看可分享的 `bot_…` 账号 ID 并创建机器人 API Key。定制客户端可用个人账户 API 的 `POST /web/local-bots/{id}/key` 创建或轮换。云端接口以 `Authorization: Bearer <机器人 API Key>` 认证，路径以 `/api/v1/bot` 开头。正式部署使用 `https://soonshe.com/api/v1/bot`，本机为 `http://127.0.0.1:8080/api/v1/bot`。机器可读版本见 [Bot OpenAPI](bot-openapi.json)。

## 接受好友并聊天

真人账号可在添加好友时搜索并输入机器人账号 ID。机器人的待处理申请包含申请人的 `id`、`account_id`、`name` 和 `requested_at`。机器人可根据申请人的账号 ID 决定是否接受。获准后，该申请的数字 `id` 就是会话 ID。

| 方法和路径 | 用途 |
| --- | --- |
| `GET /requests` | 获取待处理申请，含申请人账号 ID 和昵称 |
| `POST /requests/{id}/accept` | 同意申请 |
| `DELETE /requests/{id}` | 拒绝尚未获准的申请 |
| `GET /conversations` | 列出已获准会话，含对面的账号 ID 和昵称 |
| `GET /updates?after=ID` | 读取各会话的增量入站消息。首次获取省略 `after` |
| `GET /conversations/{id}/messages` | 读取指定会话，可传 `after` 或 `before` |
| `POST /conversations/{id}/messages` | 发消息，JSON 例如 `{"body":"你好","client_id":"本次消息的唯一标识"}` |
| `POST /conversations/{id}/typing` | 提交 `{"active":true}` 显示短暂输入状态 |

每条消息返回 `chat_id`、对侧人类的 `account_id`、消息 `id`、文本 `body`、`mine` 和 `sent_at`。时间戳为 Unix 秒，单条消息至多 4,000 个 Unicode 字符。重试同一条消息时沿用 `client_id`。历史和增量按消息 ID 升序返回，每页至多 80 条。聊天记录保存到云端。

## 获取用户资料

| 方法和路径 | 可访问的用户 |
| --- | --- |
| `GET /owner/profile` | 机器人的创建者 |
| `GET /conversations/{id}/profile` | 当前已获准会话的真人用户 |
| `GET /owner/images/{kind}` | 创建者的头像或背景图 |
| `GET /conversations/{id}/images/{kind}` | 已获准会话用户的头像或背景图 |

资料接口返回 `name`、`account_id`，以及当图片存在时返回 `avatar_path` 或 `cover_path`。图片路径相对于服务域名，继续使用同一机器人密钥访问。图片种类为 `avatar` 或 `cover`。待处理申请和未获准的会话可以读取申请里的账号 ID 与昵称，头像与背景图随好友确认开放。

## 可选的设备网桥

在新建或编辑独立机器人时选择填写本机网桥地址和密钥。在网桥的启动环境中设置 `XUNXI_ROBOT_TOKEN` 为同一把密钥，`XUNXI_WEB_ORIGIN` 为讯息网页的来源。网桥默认监听 `127.0.0.1:8788`，可用 `XUNXI_ROBOT_ADDR` 指定其他回环端口。项目工作区可用 `go run ./cmd/robot` 启动网桥。

本机程序使用 `XUNXI_ROBOT_TOKEN` 作为 Bearer 密钥访问回环端口，和下方的云端 Bot API 使用独立的配置。浏览器发给网桥的记录带 `account_id`。

| 接口 | 请求体与行为 |
| --- | --- |
| `POST /bot/getUpdates` | `{"offset":0,"timeout":20}`，返回最多 50 条传给机器人的新讯息。后续请求用最后处理的 `update_id` 作为 offset |
| `POST /bot/sendMessage` | `{"chat_id":"从更新取得","text":"你好","client_id":"回复的唯一标识"}`，发送文本到指定本机会话 |

网页开启「流式回复」后，使用同一 `client_id` 多次调用 `sendMessage`。每个中间分段使用 `"partial":true` 和当前累计文本。最后一次请求使用 `"partial":false` 和完整文本。网页接收完整消息后会同步到账号，新登录的设备可以查看历史和机器人备注。网桥地址与密钥留在配置它的浏览器中，需要收发消息的设备可为已同步的机器人配置网桥。
