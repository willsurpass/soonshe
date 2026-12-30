# 个人账户 API

[开发文档](README.md) · **简体中文** / [English](account-api.en.md)

这是讯息 soonshe 的产品介绍与开发文档仓库，不包含项目完整源码。讯息是一款支持一对一私聊和[群聊内测](#群聊内测)的网页版通讯服务，提供账户 API 和机器人 API。

用一把 API Key 和这份文档，就可以让 AI Agent 帮你做自己的讯息客户端。网页、桌面程序和 ESP32 都可以使用同一套 HTTPS API。

个人账户 API Key 和官方网页会话使用相同的账户权限。账户管理、资料、好友、聊天、同步和机器人管理均可通过 API 使用。旧版绑定收件人的设备密钥沿用原有接入方式。

## 准备两样东西

1. **一把 API Key。** 在 `/login/` 登录讯息，进入 `/app/` 聊天界面。在「设置 → 个人账户 API → 创建密钥」填入名称并生成。网页定制客户端和联网设备可使用同一把密钥。
2. **这份文档的仓库链接。** 官方网页的「API 文档」会打开本仓库。将链接提供给 Agent，让它先读 [OpenAPI](./openapi.json)，再按你希望的样式或设备规格编写客户端。

把真实密钥填进客户端的本地配置，或者通过开发环境的密钥功能提供给 Agent。命令行例子使用 `SOONSHE_API_KEY` 环境变量。对外分发客户端时，由使用者各自配置密钥。每把密钥只完整显示一次，可以在网页端单独撤销。

### 注册邮箱

注册默认关闭，是否开放以官网注册入口为准。暂停期间，`POST /auth/code` 和 `POST /auth/register` 返回 HTTP `403` 和 `{"error":"注册暂未开放"}`，不会发送注册验证码或创建账号。登录和找回密码仍然可用。

开放注册后，同一邮箱每个自然日最多发送 3 次注册验证码，每次至少间隔 60 秒。邮箱地址忽略大小写和首尾空格。北京时间零点重置每日次数，跨日仍须满足 60 秒间隔。发送失败不扣次数，验证码过期或注册未成功不会返还次数。第三封邮件里的验证码在有效期内仍可使用。若未收到验证码，请检查垃圾邮件，发件地址为 `hello@soonshe.com`。

因邮箱冷却时间或每日上限被拒绝时，`POST /auth/code` 返回 HTTP `429`，响应头 `Retry-After` 表示至少还需等待的秒数。登录、找回密码和换绑邮箱单独计数。

注册和换绑邮箱都只接受以下邮箱后缀。申请验证码和提交变更时均完整匹配域名。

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

正式地址为 `https://soonshe.com/api/v1`。本机验收可使用 `http://127.0.0.1:8080/api/v1`。发送 JSON 请求时带上 `Content-Type: application/json`，身份验证使用 `Authorization: Bearer <API Key>`。

```sh
SOONSHE_API_BASE='http://127.0.0.1:8080/api/v1'
curl --fail-with-body \
  -H "Authorization: Bearer ${SOONSHE_API_KEY:?请先设置 SOONSHE_API_KEY}" \
  "$SOONSHE_API_BASE/me"
```

### 设备名额

每个账号最多同时登录 **5 台设备**。网页和个人账户 API 共用名额。独立机器人使用单独的 Bot API。

- 同一浏览器中共享登录状态的标签页只占一个名额。网页退出登录或 30 天会话到期后释放名额。
- 首次安装客户端时，随机生成一个不超过 128 字节的 ASCII 标识并保存在本机。每次请求都在 `X-Soonshe-Device-ID` 请求头中发送同一个值，包括建立和重连事件流时。请勿用邮箱、硬件地址或密钥作标识。
- 服务端按 API Key 和设备标识的组合计数。创建密钥不占名额，首次通过认证时占用。API 会话有效期为 30 天，继续使用时每天最多续期一次。
- 旧客户端可省略该请求头，此时按密钥和 `User-Agent` 的组合计数。共用相同密钥和 `User-Agent` 的设备会被视为一台，修改 `User-Agent` 或改用设备标识可能额外占用名额。

第 6 台设备登录成功时，**最早登录的设备自动退出**。收取验证码、验证失败、当前浏览器重新登录或 API 续期都不会挤掉其他设备。日常使用和续期不改变登录顺序。

如果 API 设备被挤下线，事件流会断开，原会话有效期内的普通请求会返回 HTTP `401`。请停止轮询和自动重连。用户手动重新登录时，沿用原设备标识，仅在这一次 `GET /me` 或 `GET /device` 请求中添加 `X-Soonshe-Device-Login: 1`。重新登录也遵循 5 台设备的规则。

自动退出只影响对应设备，其他设备仍可使用同一把密钥。**用 Bearer 密钥调用 `POST /auth/logout` 会撤销整把密钥**，使用它的所有设备都会退出。

### 注销账号

在官方网页端打开「设置 → 注销账号」，输入当前密码并确认。所有设备会立即退出，个人 API Key、设备密钥及该账号下所有独立机器人的 Bot Key 同时停用。调用账号 API 或 Bot API 将返回 HTTP `401`，请暂停自动重试。

从提交成功起 7 天（168 小时）内，在官方网页端完成登录和邮箱验证会自动取消注销。仅获取验证码或调用 API 无法取消。原本有效且未撤销的密钥会恢复使用，其他网页设备需要重新登录。超过期限后，账号、消息、机器人和相关云端数据将永久删除，密钥无法恢复。

### 自己做客户端

自定义客户端可以自行设计界面。官方网页的在线标记和未读提示在浅色模式下使用 `#2563EB`，深色模式下使用 `#3478F6`。

| 想做什么 | 从哪里开始 |
| --- | --- |
| 显示自己的账号、昵称和隐私选项 | `GET /me`、`PATCH /me` |
| 按账号 ID 查找和添加好友 | `GET /contacts/lookup?q=账号ID`、`POST /contacts` |
| 查看和接受好友申请 | `GET /contacts`、`PATCH /contacts/{id}` |
| 编辑联系人的备注名和备注 | `PATCH /contacts/{id}/remarks` |
| 移除真人好友、拒绝或撤回申请 | `DELETE /contacts/{id}` |
| 查看将我删除的好友和独立机器人 | `GET /removed-contacts` |
| 列出会话和未读数 | `GET /conversations` |
| 加载新消息、翻旧消息或搜索 | `GET /conversations/{id}/messages`，可传 `after`、`before` 或 `q` |
| 发文本或 Emoji | `POST /conversations/{id}/messages` |
| 更新已读、在线和正在输入状态 | `POST /conversations/{id}/read`、`POST /presence`、`POST /conversations/{id}/typing` |
| 使用自己的云端模型机器人 | `/provider-bots` 和 `/provider-bots/{id}/messages` |
| 管理独立机器人、创建它的 Bot API Key | `PUT /web/local-bots/{id}`、`POST /web/local-bots/{id}/key` |
| 收发已添加的独立机器人会话 | `GET /independent-contacts`、`/independent-contacts/{id}/messages` |
| 同步聊天事件、状态和机器人未读 | `GET /web/events`、`GET /web/conversation-status`、`GET /web/bot-status` |
| 管理个人账户密钥 | `GET /tokens`、`POST /tokens`、`DELETE /tokens/{id}` |

好友的数字 `id` 用于接口路径，公开 `account_id` 用于好友搜索和发送好友请求。账户邮箱仅可从自己的 `GET /me` 读取。消息按数字 `id` 升序返回，时间戳是 Unix 秒。好友消息每页最多 80 条，翻页和断线恢复见[增量同步](#增量同步)。

收到的申请显示为 `incoming`，发出的申请显示为 `outgoing`。接收方可接受真人申请（`PATCH /contacts/{id}`）或独立机器人申请（`PATCH /independent-contacts/{id}`）。独立机器人申请带有 `kind: "independent"`，同意后关系变为 `friend`，双方可以发信。

对方移除你后，`GET /removed-contacts` 返回只读会话列表，空列表为 `[]`。每项包含 `kind`、`id`、`account_id`、`name` 和 `status: "removed"`。按 `kind` 和 `id` 组合区分会话。以下两种记录即使数字 ID 一样，也属于不同会话。

| 类型 | 历史记录请求示例 |
| --- | --- |
| `friend`（真人账号 ID 为 7） | `GET /conversations/7/messages` |
| `independent`（机器人会话 ID 为 7） | `GET /independent-contacts/7/messages` |

客户端应隐藏发送入口，停止发送已读和输入状态。服务端会拒绝发信。主动移除者看不到这条只读记录。拒绝或撤回申请不会新增记录，重新发起申请期间仍可查看历史。双方再次成为好友后，记录从只读列表移回正常会话。

通过 `PATCH /contacts/{id}/remarks` 为已添加的真人联系人设置 `alias`（备注名，最多 32 字）或 `remark`（备注，最多 80 字）。两项均为单行文字，省略字段会保留原值，提交空字符串会清除对应字段。接口返回保存后的备注名和备注，空字段会省略。两项仅对设置者可见，随账号同步，可从 `GET /contacts` 和 `GET /conversations` 读取。`name` 始终是联系人的原昵称。官方网页有备注名时优先显示备注名，备注用于替代聊天顶栏的默认「好友」状态。

设置 `searchable_by_id: false` 后，按账号 ID 查找或发送新好友请求会返回 404。已有好友关系及消息接口照常使用。

`GET /me` 的 `chat_colors.dark` 和 `chat_colors.light` 保存纯色模式的两套配色。`background`、`incoming`、`outgoing` 对应聊天背景和双方气泡。壁纸模式使用 `wallpaper_chat_colors`，按图案 ID 分开保存深浅两套 `incoming`、`outgoing` 和 `time`。例如用 `PATCH /me` 发送 `{"wallpaper_chat_colors":{"pattern-15":{"dark":{"incoming":"#18223A"}}}}` 只改星际深色的对方气泡。两种模式的「时间数据」使用 `time`，兼容旧 `date` 字段。颜色格式为 `#RRGGBB`，空字符串恢复对应默认。代码块背景和语法高亮由网页为每套主题匹配。

`chat_wallpaper` 是当前启用的聊天壁纸，随账号同步。新注册账号默认启用 `pattern-15`（星际）。用 `PATCH /me` 传入 `pattern-15`、`pattern-16`、`pattern-19`、`pattern-26`、`pattern-27`、`pattern-28`、`pattern-31`、`pattern-32` 或 `pattern-33`。官方网页根据当前主题为同一图案应用对应的浅色或深色渐变。提交空字符串会关闭壁纸并使用 `chat_colors` 中的纯色背景。SVG 由服务域名的 `/wallpapers/{图案 ID}.svg` 提供并支持浏览器缓存。

`GET /me` 和 `PATCH /me` 的响应包含只读字段 `last_chat_wallpaper`，记录最近启用的图案 ID。关闭壁纸时仍会保留该值，空字符串表示账号尚无壁纸记录。再次开启时，可把该 ID 作为 `chat_wallpaper` 提交。

`date`、`glass`、`inbox_bar` 和 `composer_bar`、`header_bar`、`search_bar` 继续支持已有客户端。官方网页使用固定的顶部、输入和会话搜索长条配色。

`GET /me` 返回账号的界面语言 `interface_language`，空字符串表示账号尚未选择，可使用设备的语言设置。用 `PATCH /me` 提交 `zh-CN` 或 `en` 可更新账号的语言。主题偏好 `theme_mode` 可设为 `system`、`light` 或 `dark`。空字符串表示账号尚未设置主题，有效主题默认跟随系统。

`chat_font_size` 是按账号同步的消息字号，单位为像素，默认 14。用 `PATCH /me` 提交 12 至 24 的整数可调整。

`profile_name_color` 对应封面头像下方显示名称的颜色。用 `PATCH /me` 提交 `#RRGGBB` 颜色或空字符串恢复默认。已添加的好友可从 `GET /contacts` 和 `GET /conversations` 读取该颜色。

同一账号及其机器人请逐张上传图片。并发上传或短时间内请求过多也可能返回 HTTP `429`，不代表当天的额度一定已用完。

使用 `PUT /me/images/{kind}` 上传个人头像或主页背景图。每个账号及其每个机器人，头像和背景图均各有每天 2 次成功上传额度，在 UTC+8 零点刷新。超额时返回 HTTP `429`。删除图片不退回当日额度。

服务器只保存压缩后的当前图片，不保留上传原文件。静态头像和背景图的边长分别最多为 768 和 1,536 像素，小图不会放大。静态图片通常转为 WebP，小尺寸 PNG 可能保留 PNG 格式。动态 GIF 保留动画，最多支持 512 帧，所有帧合计不超过 3,200 万像素。客户端应按响应的 `Content-Type` 解码，并用返回的 `version` 刷新缓存。

读取本人、好友或机器人的图片时，可把 `avatar_version` 或 `cover_version` 放在图片地址的 `v` 参数中，例如 `GET /profiles/7/avatar?v=42`。版本为 0 时不加载该图。版本变更后使用新地址。版本匹配时，浏览器可在当前登录会话下私有缓存图片 30 天。使用 API Key、未提供版本或版本不匹配时，响应仍为 `no-store`。

`GET /me` 和 `PATCH /me` 支持账号时区 `time_zone` 及后缀开关 `show_time_zone`。时区接受固定偏移量（如 `UTC+8`、`UTC-5`、`UTC+5:30`）或 IANA 名称。固定偏移量的范围为 `UTC-12` 至 `UTC+14`，空字符串表示跟随设备。官方网页把所有消息的时间换算为查看者的时区。开关默认开启。

`time_format` 是按账号同步的时间格式。用 `PATCH /me` 提交 `24h`（默认）或 `12h`（带 AM 或 PM）来更新。官方网页的讯息列表仅显示时分，聊天记录和搜索结果继续显示日期。

直聊、模型机器人和设备发信的 `sent_at` 由服务端生成，单位是 Unix 秒。发送时可传 `time_zone` 记录本次发送使用的时区。省略时使用账号已选的时区，账号也未设置时则省略消息的时区字段。修改账号时区后，新消息使用新时区，已有消息保留发送时保存的时区。以同一个 `client_id` 重试成功发送的消息时，返回原有记录。

自制客户端直接用 `Authorization: Bearer <个人账户 API Key>` 调用 `GET /me` 校验身份。官方网页每次重新登录要求账号 ID、绑定邮箱、密码和邮箱验证码。账号 ID、邮箱和密码也由官方网页修改，成功后其他网页会话退出，当前浏览器获得新会话，所有个人账户 Key 失效。独立机器人 Key 继续有效。使用账号 Key 调用 `POST /auth/logout` 会撤销当前 Key。

官方网页在注册、登录、重置密码、修改登录信息和申请注销时自动完成一次性安全校验。定制客户端请使用个人账户 API Key。验证码请求成功只表示已受理，不代表账号存在、密码正确或邮件已送达。登录时须同时通过验证码和密码验证。验证失败后请重新获取验证码。

修改账号 ID、创建独立机器人或修改机器人 ID 都有尝试次数限制，ID 不可用也计入尝试次数，但不占用成功修改资料的额度。收到 HTTP `429` 时请等待再试。如果响应包含 `Retry-After`，请按指定秒数等待。

官方网页修改登录信息时可同时保存昵称。定制客户端可用 `PATCH /me` 修改昵称，现有 API Key 继续有效。

昵称、账号 ID、邮箱和密码分别计算滚动额度，只计实际修改成功的记录。昵称在 24 小时内最多改 5 次，账号 ID 在 24 小时内最多改 1 次，邮箱在 120 小时内最多换绑 1 次，常规密码修改在 24 小时内最多 3 次。网页和 API 共用额度。某项达到上限时，整次更新返回 HTTP `429`，`limits` 列出已经达上限的字段和下一次可修改时间。

```json
{"error":"修改次数已达上限","limits":[{"field":"account_id","retry_at":"2026-11-22T08:15:37Z"}]}
```

`field` 为 `name`、`account_id`、`email` 或 `password`，`retry_at` 是 UTC 的 RFC 3339 时间。一般请求频率限制返回的 `429` 可能只有 `error`。

登录页可通过账号 ID 和绑定邮箱找回密码。先向 `POST /auth/password-reset-code` 提交 `account_id`、`email`。语法有效的请求统一返回 `204`，匹配时向原绑定邮箱发送验证码。验证码 10 分钟内有效，每次最多验证 5 次。再向 `POST /auth/password-reset` 提交 `account_id`、`email`、`code` 和 `new_password`。重置成功返回 `204`，旧会话和个人账户 API Key 随即失效。找回密码独立于常规改密额度。

发送消息的请求体可以是 `{"body":"你好 👋","client_id":"你的随机消息标识"}`。一条消息最多 4,000 个 Unicode 字符。为每条消息生成新的 `client_id`，重试同一条消息时沿用原来的 `client_id` 和发送内容。

好友消息、独立机器人会话中自己发出的消息和模型对话轮次会在发送响应、实时事件和历史记录中返回 `client_id`。客户端可用它把待发送气泡与先到达的确认关联起来，再按服务端 `id` 合并同一条记录。好友收不到发送方的 `client_id`。设备接口的发送响应仍只返回消息编号、时间和可选的时区。

好友消息保存到对方账号即为送达，对方的设备可以离线。只在自己的 `show_read` 和会话的 `read_receipts` 都为真时，根据消息的 `read` 或会话的 `read_through` 显示已读。

`body` 始终是字符串，可以包含普通文本、Emoji 或 Markdown 源文，例如 `{"body":"**你好**，公式为 $x^2$","client_id":"example-001"}`。服务端原样保存格式标记、缩进和换行，历史和实时事件仍返回同一字段。网页支持 GFM 表格、`++下划线++` 和 LaTeX，HTML 标签以文字显示。定制客户端可按同一规则渲染，或直接显示原文。

行内文字颜色使用 `[color=red]文字[/color]`、`[color=blue]文字[/color]`、`[color=green]文字[/color]` 或 `[color=#A855F7]文字[/color]`。预设色依次对应 `#E53935`、`#3F83F7`、`#27864A`。自定义色只接受六位十六进制数，开始和结束标记在同一行。发送、历史和同步仍通过同一个 `body`。代码块中的颜色标记以代码文字显示，代码高亮独立处理。

模型机器人可在创建或编辑时设置 `remark` 和 `stream_reply`。`remark` 最多 80 个字，提交空字符串可恢复默认备注。开启后，给消息请求添加 `Accept: application/x-ndjson` 可逐行接收 `{"delta":"…"}`，最终接收包含 `turn` 的记录。异常中断会返回 `error`。只保存完成的回复。

### 机器人管理

单个账号最多拥有 7 个机器人，模型机器人和独立机器人共用额度。达到上限时，创建接口返回 HTTP `409`。已有机器人可以继续编辑或移除。

模型机器人由所属个人账号使用。通过 `POST /provider-bots` 创建，或用 `PATCH /provider-bots/{id}` 更新名称、备注、请求地址、模型、提示语、服务商密钥和流式设置。昵称、头像和背景图按 `share_owner_name` 和 `share_owner_images` 的授权范围发送，两项默认关闭。图片需要支持图像输入的模型。

新建或修改的模型提示语 `prompt` 最多 1500 个 Unicode 字符。已有较长的提示语可以原样保留，调整其他配置时仍可提交现有值。

模型服务在每轮请求中收到机器人名称。首轮还会收到 soonshe 平台介绍、Markdown 格式规则和已授权的主人资料。机器人自己的头像和背景图在首次有图或图片更改后，随下一轮请求发送给支持图像输入的模型。服务商明确拒绝图像输入时，会以文字重新请求。

服务端在成功保存回复后记录已发送的上下文。已有历史但尚未发送当前版本资料的会话会在下一次发信时补发。更换模型或请求地址、重新开启主人资料共享后，下一轮会重新初始化。失败时可沿用 `client_id` 重试。资料与用户的 `body` 和聊天历史分开。

格式规则包含下划线 `++文字++`、LaTeX 上下标（如 `$H_2O$` 和 `$x^2$`）、预设及 HEX 文字颜色，以及其余已支持的 Markdown 格式。会话已经初始化时，只在下一轮补发尚未收到的新版格式规则。

独立机器人用 `PUT /web/local-bots/{id}` 创建或编辑，`id` 是客户端生成的固定 UUID，例如 `crypto.randomUUID()`。提交 `{"name":"我的机器人","account_id":"myrobot","remark":"可选备注","stream_reply":false}`。`account_id` 支持 1–17 个英文字母或数字，不区分大小写，与真人账号和其他独立机器人共享唯一性。新建时留空会自动分配，编辑时留空会保留原 ID。若修改已有 Key 的机器人 ID，保存响应一次性返回新的 `key`，旧 Key 当即失效，已有关系和聊天记录保留。`share_owner_name` 和 `share_owner_images` 由主人授权，默认关闭。

`POST /web/local-bots/{id}/key` 创建或轮换机器人的密钥，返回的 `key` 用于 [独立机器人 Bot API](./bot-api.md)。创建者自动获得一个会话，其数字编号 `chat_id` 由保存接口和 `GET /web/bot-status` 返回。创建者可以通过 `/independent-contacts/{chat_id}/messages` 与机器人对话。其他用户发出好友申请，机器人运营程序使用该密钥处理申请与会话。个人客户端用 `GET /independent-contacts` 查询关系、会话 ID、`kind: "independent"`、未读数和备注 `remark`。备注为空或申请待通过时会省略 `remark`。

删除自己创建的独立机器人时，`DELETE /web/local-bots/{id}` 会删除该机器人的云端会话记录、停用密钥并释放公开 ID。请在确认窗口中显示即将释放的 ID。

独立和模型机器人的图片均可通过 `/bot-images/{botType}/{id}/{kind}` 读取、上传或移除。所属账号上传时，模型机器人用 `provider` 和模型机器人 ID，独立机器人用 `local` 和创建时的 UUID。`kind` 为 `avatar` 或 `cover`，PUT 请求体为图片字节，接受 PNG、JPEG、WebP 或 GIF，正方形且单张至多 2 MB。每日上传限制与个人图片相同，按机器人和图片类别独立计算。已添加的用户用 `independent` 和会话 ID 只读查询。

创建或编辑两种机器人时均可提交 `profile_name_color`，格式为 `#RRGGBB`。该颜色用于封面头像下方的机器人名称。编辑时省略该字段会保留原色，提交空字符串恢复默认。通过好友申请的用户可从 `GET /independent-contacts` 读取独立机器人的颜色。

### 增量同步

自定义客户端能通过带 `Authorization` 请求头的流式请求读取 `GET /web/events`。事件 `friend-message`、`provider-turn`、`local-bot-message` 和 `independent-message` 只包含对应的新记录。独立机器人的流式草稿通过 `independent-partial` 事件发送，包含 `chat_id`、`client_id` 和当前累计文本 `body`。同一 `client_id` 的最终消息替换草稿。断线重连后可用消息接口的游标补齐已保存的记录。

`GET /web/conversation-status` 为每位好友返回 `id` 和 `latest_id`。后者是双方最近一条消息的编号，尚无消息时为 `0`。其他设备可能已将消息标为已读，因此即使 `unread` 为零，也要核对同步进度。

1. 首次同步时调用 `GET /conversations/{id}/messages` 获取最新一页。若返回 80 条，用本页最小的消息编号作为 `before` 继续向前翻页。历史保存完成后，记下第一页的最大消息编号作为该会话的同步游标。
2. 重新打开客户端、恢复网络或定期检查时，如果 `latest_id` 大于游标，用 `GET /conversations/{id}/messages?after=游标` 拉取新消息。按编号去重，每页成功保存后推进游标，直到追上 `latest_id`。
3. 实时推送可以立即显示。单独收到一条推送时保留原来的同步游标，以免跳过之前漏收的消息。

收到好友申请等联系人变更时，`contacts-changed` 事件会通知客户端刷新联系人、独立机器人和只读会话列表。事件数据为 `{}`。

当前账号标记会话已读后，`read-state` 事件会通知该账号的其他在线客户端，数据为 `{}`。收到该事件时，可刷新相关会话的未读状态。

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

想按一下实体按钮就发信，可参考 [ESP32 按钮发信器接入指南](./examples/esp32-sender/README.md)。

### 返回状态

| HTTP | 含义 |
| --- | --- |
| `200` | 读取或更新成功 |
| `201` | 创建或发送成功，重试已接受的消息也会返回成功 |
| `204` | 操作成功，无响应体 |
| `400` | 检查请求格式、参数和消息长度 |
| `401` | 设备已退出，或密钥缺失、无效、已撤销或已停用 |
| `403` | 密钥类型不适用、请求来源不符或注册暂停 |
| `404` | 记录不存在，或当前账号不可访问 |
| `409` | 会话已不可用，或相同 `client_id` 对应了另一条内容 |
| `429` | 请求太频繁，延迟后再试 |

错误体包含 `error` 字段。完整请求与响应结构见 [OpenAPI](./openapi.json)。

## 群聊内测

**群聊功能正在内测。** 如需创建群聊，请发邮件至 [hello@soonshe.com](mailto:hello@soonshe.com) 申请内测资格。加入已有群聊无需申请内测资格。

网页端在「列表 → 群聊」中加入或新建群聊。点群头像进入群管理。自定义客户端使用个人账户 API Key，沿用上文的 `/api/v1` 前缀。独立机器人密钥和限定接收者的设备密钥不能使用这些接口。

1. `GET /groups` 返回 `enabled`、`can_create` 和 `groups`。关闭群聊时隐藏入口并暂停操作，已有群保留。仅撤回建群授权时，群主仍能管理原有群。只在 `can_create` 为真时显示建群入口。
2. `POST /groups` 传入 `name`（1–32 个字符）、`account_id`（1–17 位英文字母或数字，统一为小写）和可选的 `searchable`（默认关闭）。群 ID 与用户及独立机器人共用，冲突返回 `409`。每个账号每 24 小时最多尝试 20 次，冲突也计入。后续路径中的 `{id}` 使用返回的数字 `id`。
3. `GET /groups/lookup?q=群ID` 精确查找可搜索的群。对 `/groups/{id}/members` 发送 `POST`，传入 `action` 和下表中对应的字段。`GET /groups/{id}` 返回成员列表，群主还能看到申请和待接受的邀请。

| action | 附加字段 | 用途 |
| --- | --- | --- |
| `request` | `account_id` 为群 ID | 申请加入可搜索的群，等待群主批准 |
| `request_friend` | `user` 为群成员的数字用户 ID | 向同群成员发送好友申请 |
| `invite` | `account_id` 为好友 ID | 群主邀请好友，也可用于隐藏的群 |
| `accept` | 无 | 接受邀请 |
| `approve` | `user` 为申请人的数字用户 ID | 群主通过申请 |
| `remove` | `user` 为目标数字用户 ID | 群主移出成员、拒绝申请或撤回邀请 |
| `leave` | 无 | 退群、拒绝邀请或撤回申请，群主不能退群 |

**文字消息**　成员可对 `/groups/{id}/messages` 发送 `POST`，传入 `body`（1–4,000 个 Unicode 字符，可含 Markdown 和 Emoji）以及可选的 `client_id`、`time_zone`。重试同一条消息时复用 `client_id`。不支持附件。`GET` 同一路径返回至多 80 条消息，按数字消息 ID 升序排列，含 `sender_name` 和 `sender_account`。`before` 与 `after` 二选一，另可传 `q` 搜索正文。向 `/groups/{id}/read` 发送 `POST` 并传入 `up_to` 更新自己的已读位置，自己发出的消息在送达时显示蓝色单勾。开启已读标识时，只要另一位开启了已读标识的成员读到，就显示蓝色双勾。自己在其他设备阅读不计入。消息的 `read` 表示这一状态，不公开读者名单。客户端可用 `/groups` 返回的 `read_ranges` 更新本机缓存中自己发出的消息，每个区间包含首尾两个消息 ID。

**发言人头像**　用消息的数字 `sender` 匹配 `GET /groups/{id}` 中的成员 `id`。当成员的 `avatar_version` 大于 0 时，可通过 `GET /groups/{id}/members/{user}/avatar?v={avatar_version}` 读取当前头像，`{user}` 为成员的数字 ID。双方都须是当前成员，无需互为好友。此接口只提供头像。网页登录会话可私有缓存版本匹配的头像 30 天。使用 API Key、未提供 `v` 或版本不匹配时，响应均为 `no-store`。刷新成员列表后，头像版本变化时请更新图片地址。成员已退群、版本为 0 或图片加载失败时，改用昵称首字。网页端在其他成员的每条群消息左侧显示头像，连续发言也逐条显示。自己发的消息不显示头像。点击头像可打开个人资料，查看昵称和账号 ID。

**群内添加好友**　仅在 `can_request_friend` 为真时显示「添加好友」。向 `/groups/{id}/members` 发送 `POST`，`action` 填 `request_friend`，`user` 填群成员的数字用户 ID。双方都须在群内，且对方允许通过账号 ID 搜索。返回 `204` 表示申请已发出，仍需对方同意。用 `GET /contacts` 获取申请状态，用 `PATCH /contacts/{id}` 接受收到的申请。若返回 `409`，请刷新联系人列表。同群关系不会额外开放个人背景图。

**同步**　`GET /web/events` 的 `groups-changed` 事件只通知变更。收到通知或断线重连后，重新获取 `/groups`，仅对 `status=member` 的群增量拉取消息。按账号、群和 `membership` 隔离缓存，成员身份消失或变化时清除旧缓存。每次入群只能看到本次加入后的消息。

**群资料**　群主用 `PATCH /groups/{id}` 同时提交 `name` 和 `searchable`。成员可用 `GET /groups/{id}/images/{kind}` 读取 `avatar` 或 `cover`。群主用 `PUT` 上传不超过 3 MB 的正方形图片原始字节，支持 JPEG、PNG、WebP 和 GIF，每群每类每天最多成功上传两次，按北京时间计算。`DELETE` 同一路径移除图片。图片仅用于群资料。

**解散**　群主调用 `DELETE /groups/{id}` 后，群、成员关系、群资料图片和群消息永久删除，群 ID 释放。再次建群仍须持有建群权限，使用相同的群 ID 也无法恢复原群。
