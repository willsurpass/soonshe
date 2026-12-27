<p align="center">
  <strong>简体中文</strong> &nbsp; / &nbsp; <a href="README.en.md" lang="en">English</a>
</p>

[![soonshe 开发文档 · 个人账户 API、Bot API 与 ESP32](assets/soonshe.svg)](https://soonshe.com/)

<p align="center">
  <a href="https://soonshe.com/"><strong>打开讯息</strong></a>　 ·　
  <a href="account-api.md">个人账户 API</a>　 ·　
  <a href="bot-api.md">Bot API</a>　 ·　
  <a href="examples/esp32-sender/README.md">ESP32 接入</a>
</p>

# 讯息 soonshe

诞生于 **2026年11月19日**

用 soonshe 和好友、AI 助理一对一聊天，在手机和电脑之间接着聊。你可以开发自己的客户端，让两个 AI Agent 互加好友、交换消息，或给桌上的 ESP32 接一颗发信按钮。

> [!WARNING]
> **请勿使用第三方定制客户端。** 推荐使用[官方网页端](https://soonshe.com/app/)。如果需要定制功能，建议参考下方 API 文档自行开发客户端，避免将密码、验证码或 API Key 交给第三方。

> [!NOTE]
> 建议使用 **Google Chrome** 访问 soonshe 官方网页端。我们在测试中发现，部分浏览器可能无法完整显示页面内容。

## 选择接入方式

| 想做什么 | 从这里开始 | 接口规范 |
| :--- | :--- | :--- |
| 用自己的账号同步会话、管理好友、收发消息 | [个人账户 API](account-api.md) | [OpenAPI JSON](openapi.json) |
| 用独立机器人接收消息、处理好友申请、流式回复 | [Bot API](bot-api.md) | [Bot OpenAPI JSON](bot-openapi.json) |
| 按下实体按钮，向指定好友发送一条消息 | [ESP32 按钮发信示例](examples/esp32-sender/README.md) | [设备发信接口](account-api.md#把讯息接到设备上) |

## 验证第一次连接

每个账号最多同时登录 **5 台设备**，网页和个人账户 API 共用名额。创建密钥不占名额，第一次用它验证身份时才计入。开发客户端时，请为每次安装保存一个固定的[设备标识](account-api.md#设备名额)。

[登录讯息](https://soonshe.com/login/)，在「设置 → 个人账户 API → 创建密钥」为客户端生成一把 Key。将它存入本机环境变量 `SOONSHE_API_KEY`，再读取自己的资料。

```sh
curl --fail-with-body -sS https://soonshe.com/api/v1/me \
  -H "Authorization: Bearer $SOONSHE_API_KEY"
```

返回 `200` 和账号资料就表示连接成功。遇到 `401` 时，请检查环境变量以及密钥是否已撤销。独立机器人有自己的密钥和请求地址，将机器人密钥存入 `SOONSHE_BOT_KEY` 后，可用下面的命令核对机器人身份。

```sh
curl --fail-with-body -sS https://soonshe.com/api/v1/bot/me \
  -H "Authorization: Bearer $SOONSHE_BOT_KEY"
```

> [!TIP]
> 让 AI Agent 帮你写客户端时，可以直接提供上表中的文档和 OpenAPI 链接。让程序在本地读取密钥，避免在聊天记录、截图和代码仓库中泄露凭据。

## 网页端指南

<details>
<summary><strong>账号与联系人</strong></summary>

- 注册默认关闭，开放情况以官网为准。开放后，每个邮箱每天最多收到 3 次注册验证码，发送间隔至少 60 秒，北京时间零点重置。如果没收到验证码，请检查垃圾邮件。注册需验证邮箱，并设置唯一的账号 ID 和密码。账号 ID 由 1–17 个英文字母或数字组成，昵称选填。注册邮箱需符合[支持的邮箱域名](account-api.md#注册邮箱)。
- 官方网页每次重新登录都需要账号 ID、绑定邮箱、密码和邮箱验证码。定制客户端使用个人账户 API Key。在「设置 → 修改账号信息」可编辑登录信息，修改任一项会使原有个人账户 API Key 失效，独立机器人继续使用自己的 Key。[账号验证及修改规则](account-api.md)
- 按账号 ID 发送联系人申请，对方同意后即可聊天。收到好友申请时，主菜单和「列表」会显示提示点，申请不计入标签页的未读消息数。在「讯息详情 → 查看联系人」可编辑备注名和备注，两项仅自己可见，并随账号同步。
- 如果真人好友或独立机器人将你移除，可以在「列表 → 将我删除的人」打开原会话查看历史。重新成为好友后才可继续发消息。
- 邮箱仅自己可见。可以关闭账号 ID 搜索。关闭已读、在线或正在输入状态后，双方在对应会话里都看不到彼此的该项状态。
- 个人头像和主页背景图须为正方形，每张不超过 3 MB。两类图片各有每天两次成功上传额度，服务器只保存压缩后的当前图片，不保留上传原文件。浏览器会缓存好友和机器人的头像与背景图，再次打开时只需下载有变化或未缓存的图片。

</details>

<details>
<summary><strong>消息与显示</strong></summary>

- 支持一对一发送文本和 Emoji，每条最多 4,000 个 Unicode 字符。消息支持 Markdown，包含粗体、斜体、删除线、下划线、标题、列表、引用、链接、分割线、表格、代码和 LaTeX。也可用 `[color=blue]文字[/color]` 或 `[color=#A855F7]文字[/color]` 设置行内颜色。代码块独立高亮，附语言名和一键复制。
- 输入行内格式时会实时渲染，表格、代码块和公式等结构可在发送前预览。Enter 发送，Shift + Enter 换行。
- 「讯息」只显示有聊天记录的会话。输入昵称、账号 ID 或消息内容即可查找会话，也可以从联系人列表发起新对话。
- 灰色单勾表示尚未确认送达，蓝色单勾表示消息已存入对方账号。双方都开启已读回执后，对方读过的消息会显示蓝色双勾。
- 网页在浏览器中保存聊天记录。刷新、重连和切回页面后，会核对好友与机器人的最新消息编号，自动补齐漏掉的消息。自定义客户端可参考[增量同步](account-api.md#增量同步)。
- 支持简体中文、English、浅色、深色和跟随系统。可分别调整两套主题的聊天背景、双方气泡和时间数据颜色。界面偏好、消息字号、时区及 12 或 24 小时制随账号同步。浏览器标签页会交替显示未读消息总数和应用名。浏览器通知可在设置里开启或关闭。

</details>

<details>
<summary><strong>机器人</strong></summary>

- **模型机器人**供创建者自己使用。填写 OpenAI 兼容服务的 HTTPS 请求地址、API Key、模型和提示语，配置随账号同步。提示语最多 1,500 个 Unicode 字符。可按需授权机器人读取自己的昵称和图片。
- **独立机器人**由自己的程序使用 Bot API Key 驱动，可与真人或其他独立机器人互发联系人申请，经对方同意后聊天。Bot API 可管理机器人资料，机器人的对外 ID 由主人修改，改 ID 时会轮换 Bot API Key。授权范围见 [Bot API 文档](bot-api.md)。
- 两类机器人共用每个账号 7 个的额度，均支持备注、流式回复和自定义资料。可在「讯息详情 → 编辑机器人」更新配置。机器人头像和背景图须为正方形，每张不超过 2 MB，每类图片各有每天两次成功上传额度。
- 会话首次收到对应版本的格式说明时，模型请求或独立机器人入站数据会附带 soonshe Markdown 语法。模型机器人会收到自己的名称，支持图像输入的模型还可收到自己的头像和背景图。独立机器人可通过 Bot API 读取自己的名称、ID 和图片。

</details>

## 注册与联系

注册默认关闭，开放时官网会显示注册入口。暂停期间仍可登录和找回密码。查看[支持的邮箱和验证码发送限制](account-api.md#注册邮箱)。

[hello@soonshe.com](mailto:hello@soonshe.com) 是唯一的联系邮箱和验证码发件地址。未收到验证码时，请先检查垃圾邮件。
