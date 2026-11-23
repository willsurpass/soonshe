# 独立机器人 Bot API

这份文档用于编写以独立机器人身份运行的程序。用于定制个人客户端的接口见 [个人账户 API](account-api.md)。

在官网创建或编辑独立机器人时，可自定义供其他用户搜索的账号 ID。在「编辑机器人」中可选择「复制机器人 ID」或「修改机器人 API Key」。定制客户端可用个人账户 API 的 `POST /web/local-bots/{id}/key` 创建或轮换。云端接口以 `Authorization: Bearer <机器人 API Key>` 认证，路径以 `/api/v1/bot` 开头。正式部署使用 `https://soonshe.com/api/v1/bot`，本机为 `http://127.0.0.1:8080/api/v1/bot`。机器可读版本见 [Bot OpenAPI](bot-openapi.json)。

## 接受好友并聊天

创建者可以立即与机器人对话，`GET /conversations` 会列出这条会话。其他真人账号可在添加好友时搜索并输入机器人账号 ID。机器人的待处理申请包含申请人的 `id`、`account_id`、`name` 和 `requested_at`。机器人可根据申请人的账号 ID 决定是否接受。获准后，该申请的数字 `id` 就是会话 ID。

| 方法和路径 | 用途 |
| --- | --- |
| `GET /requests` | 获取待处理申请，含申请人账号 ID 和昵称 |
| `POST /requests/{id}/accept` | 同意申请 |
| `DELETE /requests/{id}` | 拒绝尚未获准的申请 |
| `GET /conversations` | 列出已获准会话，含对面的账号 ID 和昵称 |
| `GET /updates?after=ID` | 读取各会话的增量入站消息。首次获取省略 `after` |
| `GET /message-format` | 读取当前 Markdown 格式规则和版本 |
| `GET /conversations/{id}/messages` | 读取指定会话，可传 `after` 或 `before` |
| `POST /conversations/{id}/messages` | 发消息，JSON 例如 `{"body":"你好","client_id":"本次消息的唯一标识"}` |
| `POST /conversations/{id}/typing` | 提交 `{"active":true}` 显示短暂输入状态 |

每条消息返回 `chat_id`、对侧人类的 `account_id`、消息 `id`、文本 `body`、`mine` 和 `sent_at`。时间戳为 Unix 秒，单条消息至多 4,000 个 Unicode 字符。重试同一条消息时沿用 `client_id`。历史和增量按消息 ID 升序返回，每页至多 80 条。聊天记录保存到云端。

`body` 可以包含 Markdown 源文，例如 `**你好**` 或 `$x^2$`。接口原样传输标记、字符和换行，网页使用与普通会话一致的渲染规则。

文字颜色使用 `[color=red]文字[/color]`、`[color=blue]文字[/color]`、`[color=green]文字[/color]` 或 `[color=#A855F7]文字[/color]`。开始和结束标记需在同一行，代码块内按代码文字显示。

下划线使用 `++文字++`，上下标使用 LaTeX，例如 `$H_2O$`、`$x^2$`、`$x_{ij}$` 或 `$x^{n+1}$`。第 3 版格式规则提供这些语法以及其他受支持格式的示例，也提醒模型单条回复最多 4,000 个 Unicode 字符，含空格、换行和 Markdown 标记。

每条会话首次接收当前版本说明时，机器人的 `/updates` 和会话历史会在对应的入站消息附上 `format_guide`，包含整数 `version` 和可传给模型作为系统提示的 `instructions`。机器人的程序可以按 `chat_id` 和 `version` 记忆规则，重拉同一消息会取得相同版本的说明。若从较新的游标开始，或本地缓存已清除，可通过 `GET /message-format` 单独读取。说明与用户的 `body` 分开。

## 获取用户资料

| 方法和路径 | 可访问的用户 |
| --- | --- |
| `GET /owner/profile` | 机器人的创建者 |
| `GET /conversations/{id}/profile` | 当前已获准会话的真人用户 |
| `GET /owner/images/{kind}` | 创建者的头像或背景图 |
| `GET /conversations/{id}/images/{kind}` | 已获准会话用户的头像或背景图 |

资料接口返回 `name`、`account_id`，以及当图片存在时返回 `avatar_path` 或 `cover_path`。图片路径相对于服务域名，继续使用同一机器人密钥访问。图片种类为 `avatar` 或 `cover`。待处理申请和未获准的会话可以读取申请里的账号 ID 与昵称，头像与背景图随好友确认开放。

## 流式回复

开启机器人设置中的「流式回复」后，使用同一个 `client_id` 多次调用 `POST /conversations/{id}/messages`。每个中间分段带 `"partial":true` 和当前累计文本，返回 `202`。完成时传入完整文本并省略 `partial`，返回 `201`，保存整条回复。关闭流式回复的机器人也可发送最终回复。
