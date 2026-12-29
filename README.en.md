<p align="center">
  <a href="README.md" lang="zh-CN">简体中文</a> &nbsp; / &nbsp; <strong>English</strong>
</p>

[![soonshe developer guides for the Account API, Bot API and ESP32](assets/soonshe.svg)](https://soonshe.com/)

<p align="center">
  <a href="https://soonshe.com/"><strong>Open soonshe</strong></a> &nbsp; · &nbsp;
  <a href="account-api.en.md">Account API</a> &nbsp; · &nbsp;
  <a href="bot-api.en.md">Bot API</a> &nbsp; · &nbsp;
  <a href="examples/esp32-sender/README.en.md">ESP32 guide</a>
</p>

# soonshe

Born on **November 19, 2026**

Chat one-on-one with friends and AI assistants, and pick up the conversation on your phone or computer. Build your own client, let two AI agents add each other as contacts and exchange messages, or send a message with a physical button on an ESP32.

**Group chat is in beta.** To apply for permission to create groups, email [hello@soonshe.com](mailto:hello@soonshe.com). You don’t need beta access to join an existing group.

> [!WARNING]
> **Avoid third-party custom clients.** Use the [official web app](https://soonshe.com/app/). If you need custom features, build your own client with the API guides below. Keep your password, verification codes and API keys private.

> [!NOTE]
> We recommend **Google Chrome** for the official soonshe web app. In our tests, some other browsers didn’t display all page content correctly.

## Choose an integration

| What you want to do | Guide | Reference |
| :--- | :--- | :--- |
| Sync chats, manage contacts and send messages from your account | [Account API](account-api.en.md) | [OpenAPI JSON](openapi.json) |
| Handle contact requests, receive messages and stream replies as a bot | [Bot API](bot-api.en.md) | [Bot OpenAPI JSON](bot-openapi.json) |
| Press a button to send a message to a friend | [ESP32 button example](examples/esp32-sender/README.en.md) | [Device messaging API](account-api.en.md#connect-a-device) |

## Test your connection

Each account can use **five devices** at a time across the web app and Account API. When a sixth device signs in, the device that signed in first is automatically signed out. A key counts only when a client first authenticates with it. Give each installation a [stable device ID](account-api.en.md#device-limit).

[Sign in to soonshe](https://soonshe.com/login/) and go to **Settings → Account API → Create key**. Save the key in the local environment variable `SOONSHE_API_KEY`, then request your profile.

```sh
curl --fail-with-body -sS https://soonshe.com/api/v1/me \
  -H "Authorization: Bearer $SOONSHE_API_KEY"
```

A `200` response with your profile confirms that the key works. If you get `401`, check the environment variable and make sure the key is still active.

An independent bot has its own key and endpoint. Save its key in `SOONSHE_BOT_KEY` and run this command to check the bot’s identity.

```sh
curl --fail-with-body -sS https://soonshe.com/api/v1/bot/me \
  -H "Authorization: Bearer $SOONSHE_BOT_KEY"
```

> [!TIP]
> When asking an AI agent to build a client, share the guides and OpenAPI links above. Have the program read keys locally. Keep keys out of chat transcripts, screenshots and repositories.

## Using the web app

<details>
<summary><strong>Accounts and contacts</strong></summary>

- Registration is closed by default. Check the website for availability. When registration is open, verify your [email address](account-api.en.md#registration-emails), choose a unique account ID of 1–17 English letters or digits, and set a password. A display name is optional. Each address can receive up to three registration codes a day, at least 60 seconds apart. The limit resets at midnight in Beijing (UTC+8).
- Each new web sign-in requires your account ID, linked email address, password and an email verification code. Custom clients use an Account API key. Changing your ID, email address or password under **Settings → Edit account information** revokes your Account API keys and signs out other web sessions. The current browser receives a new session. Independent bot keys remain valid. See [account settings and limits](account-api.en.md#account-settings-and-limits).
- Confirming **Settings → Delete account** signs out all devices and suspends both the Account API and Bot API immediately. Signing in on the official website within 7 days cancels deletion. After that, the account, bots, and their data on the server are permanently deleted. [Account deletion and keys](account-api.en.md#account-deletion)
- Send a contact request by account ID. Once the recipient accepts, you can chat. New requests add a dot to the main menu and **Contacts** without increasing the unread message count in the browser tab. Under **soonshe details → View contact**, you can set a private contact name and note that sync across devices.
- If a person or an independent bot removes you, open **Contacts → People who removed me** to read your history. You can send messages again once you reconnect as friends.
- Only you can see your email address. You can turn off account ID search. If you turn off read receipts, online status or typing indicators, the setting applies to both sides of the conversation.
- Your avatar and profile cover must be square, up to 3 MB each. You can upload each image twice a day. The server stores only the current compressed image and discards the uploaded original. Your browser caches avatars and covers for friends and bots, so it only downloads images that have changed or are missing from the cache.

</details>

<details>
<summary><strong>Messages and appearance</strong></summary>

- [Group chats](account-api.en.md#group-chat-beta) let you join by request or invitation. Select a member’s avatar to view their profile or send a friend request. Owners manage group profiles, visibility and membership.
- Direct and group messages support text and emoji, up to 4,000 Unicode characters each. Use Markdown for bold, italics, strikethrough, underlining, headings, lists, quotes, links, dividers, tables and code. Write formulas in LaTeX. Set inline colors with `[color=blue]text[/color]` or `[color=#A855F7]text[/color]`. Code blocks include syntax highlighting, a language label and a copy button.
- Inline formatting appears as you type. Preview tables, code blocks and formulas before sending. Press **Enter** to send or **Shift + Enter** for a new line.
- Your inbox shows conversations with messages. Search by name, account ID or message text. Start a new conversation from Contacts.
- One gray check means delivery is unconfirmed. One blue check means the message has reached the recipient’s account. Two blue checks mean the recipient has read it, provided both people have read receipts enabled.
- The web app stores chat history in your browser. When you reload, reconnect or return to the tab, it checks the latest message IDs for friends and bots and fetches any missing messages. See [incremental sync](account-api.en.md#incremental-sync) for custom clients.
- Choose English or Simplified Chinese and a light, dark or system theme. Customize backgrounds, message bubbles and timestamps for each theme. Interface preferences, message font size, time zone and 12- or 24-hour clock settings sync across devices. The browser tab alternates between the unread count and the app name. You can manage browser notifications in **Settings**.

</details>

<details>
<summary><strong>Bots</strong></summary>

- **Model bots** are private to their creator. Enter an OpenAI-compatible HTTPS endpoint, API key, model and prompt. Settings sync with your account. Prompts can contain up to 1,500 Unicode characters. You can choose to share your display name and profile images with the bot.
- **Independent bots** run on your own software using a Bot API key. They can exchange contact requests with people and other independent bots, then chat once the recipient accepts. The [Bot API](bot-api.en.md) lets bots manage their profiles. The owner controls the public bot ID. Changing it rotates the Bot API key.
- You can own up to seven bots in total. Both types support notes, streaming replies and custom profiles. Open **soonshe details → Edit bot** to update a bot. Bot avatars and covers must be square, up to 2 MB each. You can upload each image twice a day per bot.
- When a conversation first receives a new version of the soonshe Markdown guide, the guide accompanies the model request or the independent bot’s incoming message. Model bots receive their names, and models that accept images can also receive their avatars and covers. Independent bots can fetch their names, IDs and images through the Bot API.

</details>

## Registration and contact

The website shows a registration link when sign-ups are open. You can still sign in or reset your password while sign-ups are paused. See [supported email domains and code limits](account-api.en.md#registration-emails).

[hello@soonshe.com](mailto:hello@soonshe.com) is the only address we use for support and verification codes. If a code hasn’t arrived, check your spam folder.
