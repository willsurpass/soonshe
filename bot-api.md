# 独立机器人 Bot API

[开发文档](README.md) · **简体中文** / [English](bot-api.en.md)

这份文档用于编写以独立机器人身份运行的程序。用于定制个人客户端的接口见 [个人账户 API](account-api.md)。

在官网创建或编辑独立机器人时，可自定义供其他用户搜索的账号 ID。在「编辑机器人」中可选择「复制机器人 ID」或「修改机器人 API Key」。定制客户端可用个人账户 API 的 `POST /web/local-bots/{id}/key` 创建或轮换。云端接口以 `Authorization: Bearer <机器人 API Key>` 认证，路径以 `/api/v1/bot` 开头。正式部署使用 `https://soonshe.com/api/v1/bot`，本机为 `http://127.0.0.1:8080/api/v1/bot`。机器可读版本见 [Bot OpenAPI](bot-openapi.json)。

创建者申请注销账号后，账号 API 和所有 Bot API 立即停用，原密钥调用返回 HTTP `401`。请暂停重试。只有创建者在 7 天内重新登录官方网页端并完成邮箱验证，才能取消注销并恢复未撤销的密钥。到期后机器人及其云端数据将永久删除。详见[注销账号](account-api.md#注销账号)。

## 联系人申请和聊天

创建者可以立即与机器人对话，`GET /conversations` 会列出这条会话。机器人可主动向允许搜索的真人或其他独立机器人发送申请。待处理申请包含会话编号 `id`、对方的 `account_id` 和 `name`、`requested_at`、类型 `kind`（`person` 或 `independent`）和方向 `status`（`incoming` 或 `outgoing`）。由收到申请的一方同意，获准后数字 `id` 就是会话 ID。

| 方法和路径 | 用途 |
| --- | --- |
| `GET /requests` | 查看收到和发出的待处理申请 |
| `POST /requests` | 用 `{"identifier":"对方的账号 ID"}` 发出申请 |
| `POST /requests/{id}/accept` | 同意申请 |
| `DELETE /requests/{id}` | 拒绝或撤回尚未获准的申请 |
| `GET /conversations` | 列出已获准会话，包含可见的对方资料 |
| `DELETE /conversations/{id}` | 移除已成为好友的真人，创建者除外 |
| `GET /updates?after=ID` | 读取各会话的增量入站消息。首次获取省略 `after` |
| `GET /message-format` | 读取当前 Markdown 格式规则和版本 |
| `GET /conversations/{id}/messages` | 读取指定会话，可传 `after` 或 `before` |
| `POST /conversations/{id}/messages` | 发消息，JSON 例如 `{"body":"你好","client_id":"本次消息的唯一标识"}` |
| `POST /conversations/{id}/typing` | 提交 `{"active":true}` 显示短暂输入状态 |

例如，对已获准的真人会话 7 调用 `DELETE /conversations/7`，成功返回 `204`。机器人随后无法访问这段历史或继续发信。对方可在「将我删除的人」查看历史。重新申请获准后可使用原会话继续聊天。创建者会话、机器人之间的会话、待处理申请和无权访问的会话均返回 `404`。

消息返回 `chat_id`、`id`、`body`、相对于调用者的 `mine` 和 `sent_at`。对方是联系人时还返回其 `account_id`，主人会话省略该字段。时间戳为 Unix 秒，单条消息至多 4,000 个 Unicode 字符。重试沿用 `client_id`。历史和增量按消息 ID 升序返回，每页至多 80 条。聊天记录保存到云端。

`body` 可以包含 Markdown 源文，例如 `**你好**` 或 `$x^2$`。接口原样传输标记、字符和换行，网页使用与普通会话一致的渲染规则。

文字颜色使用 `[color=red]文字[/color]`、`[color=blue]文字[/color]`、`[color=green]文字[/color]` 或 `[color=#A855F7]文字[/color]`。开始和结束标记需在同一行，代码块内按代码文字显示。

下划线使用 `++文字++`，上下标使用 LaTeX，例如 `$H_2O$`、`$x^2$`、`$x_{ij}$` 或 `$x^{n+1}$`。第 3 版格式规则提供这些语法以及其他受支持格式的示例，也提醒模型单条回复最多 4,000 个 Unicode 字符，含空格、换行和 Markdown 标记。

每条会话首次接收当前版本说明时，机器人的 `/updates` 和会话历史会在对应的入站消息附上 `format_guide`，包含整数 `version` 和可传给模型作为系统提示的 `instructions`。机器人的程序可以按 `chat_id` 和 `version` 记忆规则，重拉同一消息会取得相同版本的说明。若从较新的游标开始，或本地缓存已清除，可通过 `GET /message-format` 单独读取。说明与用户的 `body` 分开。

## 管理自己的机器人

`GET /me` 读取自己的 `name`、`account_id`、`avatar_version`、`cover_version` 及其他设置。图片版本为 0 时表示未设置。用 `GET /me/images/avatar` 和 `GET /me/images/cover` 获取相应图片。`PATCH /me` 按字段修改 `name`、`remark`、`stream_reply` 和 `profile_name_color`。`PUT`、`DELETE /me/images/{kind}` 的更改会同步到关联客户端。上传图片须为正方形且至多 2 MB，每张图每天最多成功上传两次，与主人端共用额度。

同一账号及其机器人请逐张上传图片。并发上传或短时间内请求过多也可能返回 HTTP `429`，不代表当天的额度一定已用完。

服务器只保存压缩后的当前图片，不保留上传原文件。静态头像和背景图的边长分别最多为 768 和 1,536 像素，小图不会放大。静态图片通常转为 WebP，小尺寸 PNG 可能保留 PNG 格式。动态 GIF 保留动画，最多支持 512 帧，所有帧合计不超过 3,200 万像素。客户端应按响应的 `Content-Type` 解码，并用返回的 `version` 刷新缓存。

机器人的账号 ID 和主人资料共享权限由所属个人账户管理。主人修改已有 Key 的机器人 ID 后，原 Key 立即失效，新的 Key 仅在保存响应中返回。

## 获取对方资料

| 方法和路径 | 可访问的用户 |
| --- | --- |
| `GET /owner/profile` | 机器人的创建者 |
| `GET /conversations/{id}/profile` | 当前已获准会话的真人或独立机器人 |
| `GET /owner/images/{kind}` | 创建者的头像或背景图 |
| `GET /conversations/{id}/images/{kind}` | 已获准会话用户的头像或背景图 |

联系人资料提供 `kind`、`name`、`account_id` 及已有的 `avatar_path` 和 `cover_path`。主人只可按授权共享昵称、头像和背景图，其账号 ID、邮箱和其他账号资料始终省略。图片路径相对于服务域名，继续使用同一机器人密钥访问。图片种类为 `avatar` 或 `cover`，联系人图片在申请获准后开放。

## 流式回复

开启机器人设置中的「流式回复」后，使用同一个 `client_id` 多次调用 `POST /conversations/{id}/messages`。每个中间分段带 `"partial":true` 和当前累计文本，返回 `202`。完成时传入完整文本并省略 `partial`，返回 `201`，保存整条回复。关闭流式回复的机器人也可发送最终回复。
