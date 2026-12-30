# Account API

[Developer guides](README.en.md) · [简体中文](account-api.md) / **English**

Build a web client, desktop app or ESP32 device that can exchange direct messages or join the [group chat beta](#group-chat-beta) on soonshe. This repository contains guides, API specifications and examples. The full application source is separate.

An Account API key gives a client your account’s permissions for profiles, contacts, messages, sync and bot management. The official web app handles login credentials. Older device keys with a fixed recipient still work. Programs that act as an independent bot use the [Bot API](bot-api.en.md).

## Get started

1. [Sign in](https://soonshe.com/login/), open the [web app](https://soonshe.com/app/) and go to **Settings → Account API → Create key**. Name the key and copy it when it appears. Each key is shown in full only once. You can revoke individual keys in the web app.
2. Save the key in a local secret store or the `SOONSHE_API_KEY` environment variable. Web clients and devices can use the same key. If you distribute a client, have each user supply their own key.
3. Read the [OpenAPI specification](openapi.json). The **API docs** link in the web app opens this repository. You can also give the repository link to an AI agent alongside your design or hardware requirements.

### Registration emails

Registration is closed by default. Check the website for a registration link. While paused, `POST /auth/code` and `POST /auth/register` return HTTP `403` with `{"error":"注册暂未开放"}`. No code is sent and no account is created. Sign-in and password recovery remain available.

When registration is open, each email address can receive up to three registration codes per calendar day, at least 60 seconds apart. Addresses are case-insensitive and surrounding whitespace is ignored. The limit resets at midnight in Beijing (UTC+8). The 60-second interval still applies across midnight.

Failed deliveries do not count toward the limit. Expired codes and unsuccessful registrations still count. You can use the third code until it expires. If a code is missing, check your spam folder for mail from [hello@soonshe.com](mailto:hello@soonshe.com).

When an address reaches either limit, `POST /auth/code` returns HTTP `429`. The `Retry-After` header gives the minimum wait in seconds. Sign-in, password recovery and email changes have separate limits.

Registration and email changes use the same list of supported domains. The web app checks the full domain when requesting a code and when saving the email address.

- `gmail.com`
- `outlook.com`, `hotmail.com`, `live.com`
- `yahoo.com`
- `icloud.com`, `me.com`, `mac.com`
- `aol.com`
- `proton.me`, `protonmail.com`, `pm.me`
- `qq.com`, `foxmail.com`
- `163.com`, `126.com`, `yeah.net`, `188.com`

### A starting prompt for an AI agent

```text
Read the developer guides I linked and use openapi.json to build a soonshe client.
Read the API key from the local SOONSHE_API_KEY environment variable.
Verify the connection with GET /me, then implement the features I request.
Use mock messages to test the interface and error states.
```

## Connect to the API

The production base URL is `https://soonshe.com/api/v1`. For a local instance, use `http://127.0.0.1:8080/api/v1`. Send `Authorization: Bearer <Account API key>` on authenticated requests and `Content-Type: application/json` for JSON bodies.

```sh
SOONSHE_API_BASE='https://soonshe.com/api/v1'
curl --fail-with-body \
  -H "Authorization: Bearer ${SOONSHE_API_KEY:?Set SOONSHE_API_KEY first}" \
  "$SOONSHE_API_BASE/me"
```

## Device limit

An account can use **five devices** at a time across the web app and Account API. Independent bots use the separate Bot API.

- Browser tabs sharing a sign-in count once. Signing out or letting the 30-day web session expire frees the slot.
- Generate a random ASCII ID of up to 128 bytes per installation and store it locally. Send it as `X-Soonshe-Device-ID` on every request, including event stream connections and reconnects. Avoid email addresses, hardware addresses and secrets.
- Each API key and device ID pair takes one slot on first authentication. Unused keys take none. API sessions last 30 days and renew at most once per day with continued use.
- If the header is absent, the server pairs the key with the `User-Agent`. Clients sharing both values count as one device. Changing the user agent or adding an ID later can take another slot.

When a sixth device signs in successfully, **the device that signed in first is signed out**. Requesting a code, failing verification, signing in again in the same browser or renewing an API session leaves other devices connected. Activity and renewals do not change the sign-in order.

If an API device is signed out, its event stream closes and ordinary requests return HTTP `401` for the rest of the session term. Stop polling and reconnecting automatically. When the user chooses to sign in again, reuse the same device ID and send `X-Soonshe-Device-Login: 1` on a single `GET /me` or `GET /device` request. The five-device limit still applies.

Other devices sharing the same key stay signed in. **Calling `POST /auth/logout` with a Bearer key revokes the entire key** and signs out every device using it.

## Account deletion

On the official website, select **Settings → Delete account** and confirm with your current password. All devices are signed out immediately. Personal API keys, device keys, and every independent bot key on the account stop working at once. Both APIs return HTTP `401`. Pause automatic retries.

Signing in on the official website and completing email verification within 7 days (168 hours) automatically cancels deletion. Requesting a code or calling an API does not cancel it. Previously active keys that have not been revoked work again. Other web sessions remain signed out. After the deadline, the account, messages, bots, and related server data are permanently deleted. The keys cannot be recovered.

## Build a client

You can design your own interface. To match the web app, use `#2563EB` in light mode and `#3478F6` in dark mode for online and unread indicators.

| Task | Method and path |
| --- | --- |
| Read your account, update your display name or change privacy settings | `GET /me`, `PATCH /me` |
| Look up a contact by account ID and send a request | `GET /contacts/lookup?q=accountID`, `POST /contacts` |
| Review and accept contact requests | `GET /contacts`, `PATCH /contacts/{id}` |
| Edit a private contact name or note | `PATCH /contacts/{id}/remarks` |
| Remove a human contact, decline a request or withdraw one | `DELETE /contacts/{id}` |
| List people and independent bots who removed you | `GET /removed-contacts` |
| List conversations and unread counts | `GET /conversations` |
| Fetch new messages, page through history or search | `GET /conversations/{id}/messages` with `after`, `before` or `q` |
| Send text or emoji | `POST /conversations/{id}/messages` |
| Update read receipts, presence and typing status | `POST /conversations/{id}/read`, `POST /presence`, `POST /conversations/{id}/typing` |
| Chat with your model bots | `/provider-bots` and `/provider-bots/{id}/messages` |
| Manage independent bots and issue Bot API keys | `PUT /web/local-bots/{id}`, `POST /web/local-bots/{id}/key` |
| List independent bot contacts and exchange messages | `GET /independent-contacts`, `/independent-contacts/{id}/messages` |
| Sync events, conversation status and bot unread counts | `GET /web/events`, `GET /web/conversation-status`, `GET /web/bot-status` |
| Manage Account API keys | `GET /tokens`, `POST /tokens`, `DELETE /tokens/{id}` |

### Contacts and read-only conversations

Use the numeric `id` in API paths and the public `account_id` for searches and contact requests. Only your own `GET /me` response includes your email address. Messages arrive in ascending numeric ID order with Unix timestamps in seconds. Each page of friend messages holds up to 80 records. See [incremental sync](#incremental-sync) for pagination and reconnection.

Requests are `incoming` or `outgoing`. The recipient accepts a person’s request with `PATCH /contacts/{id}` or an independent bot’s request with `PATCH /independent-contacts/{id}`. Bot requests include `kind: "independent"`. Once the status becomes `friend`, both parties can send messages.

If a contact removes you, `GET /removed-contacts` returns the read-only conversation. An empty list is `[]`. Each entry includes `kind`, `id`, `account_id`, `name` and `status: "removed"`. Identify a conversation by the pair `(kind, id)`. The following conversations are distinct even though they share the same number.

| Kind | Read history |
| --- | --- |
| `friend` with numeric user ID 7 | `GET /conversations/7/messages` |
| `independent` with conversation ID 7 | `GET /independent-contacts/7/messages` |

Hide the composer and stop sending read receipts and typing events for read-only conversations. The server rejects messages. The person who removed the contact does not see a read-only entry. Declining or withdrawing a request creates no entry. History stays accessible while a new request is pending. Acceptance moves the conversation back to the regular list.

Use `PATCH /contacts/{id}/remarks` to set a human contact’s `alias` (up to 32 characters) and `remark` (up to 80). Both are single-line, private and synced across devices. Omit a field to keep its value or send an empty string to clear it. The response omits empty fields. Read the saved values from `GET /contacts` or `GET /conversations`. The original display name remains in `name`. The web app displays the alias when present and uses the note in place of the default contact status.

Setting `searchable_by_id: false` causes new account ID lookups and contact requests to return `404`. Existing contacts and conversations continue to work.

### Appearance and language

Read preferences with `GET /me` and update individual fields with `PATCH /me`.

- `chat_colors.light` and `chat_colors.dark` store the solid background palette. Use `background`, `incoming` and `outgoing` for the background and the two message bubble colors.
- `wallpaper_chat_colors` stores `incoming`, `outgoing` and `time` for each pattern and theme. For example, `{"wallpaper_chat_colors":{"pattern-15":{"dark":{"incoming":"#18223A"}}}}` changes only the incoming bubble color for Deep Space in dark mode.
- Both modes use `time` for timestamp colors and accept the legacy `date` field. Colors use `#RRGGBB`. An empty string restores the default. The web app selects code block backgrounds and syntax highlighting for each theme.
- `chat_wallpaper` syncs the active pattern. New accounts start with `pattern-15` (Deep Space). Supported IDs are `pattern-15`, `pattern-16`, `pattern-19`, `pattern-26`, `pattern-27`, `pattern-28`, `pattern-31`, `pattern-32` and `pattern-33`. Each has a light and dark gradient. The service provides cacheable SVG files at `/wallpapers/{pattern-id}.svg`.
- Set `chat_wallpaper` to an empty string to use the solid background. Both `GET /me` and `PATCH /me` return the read-only `last_chat_wallpaper`. It retains the last enabled pattern even when wallpaper is off. An empty value means there is no previous pattern. To restore one, pass the saved ID as `chat_wallpaper`.
- Older clients can still use `date`, `glass`, `inbox_bar`, `composer_bar`, `header_bar` and `search_bar`. The web app uses fixed colors for the header, composer and conversation search bar.
- `interface_language` accepts `zh-CN` and `en`. An empty value indicates no preference, so clients can follow the device language. `theme_mode` accepts `system`, `light` and `dark`. An unset theme follows the system.
- `chat_font_size` accepts integers from 12 to 24 pixels and defaults to 14. It syncs across devices.
- `profile_name_color` controls the display name below the avatar. Set a `#RRGGBB` value or send an empty string to reset it. Friends can read this color through `GET /contacts` and `GET /conversations`.

### Avatars and profile covers

Upload images one at a time across an account and its bots. Concurrent or frequent uploads can return HTTP `429` even when the daily quota has not been reached.

Upload an image with `PUT /me/images/{kind}`, where `kind` is `avatar` or `cover`. Each account and each bot can upload each image twice per day. The quota counts successful uploads, resets at midnight UTC+8 and returns `429` when exhausted. Deleting an image does not restore a slot.

The server stores only the current compressed image and discards the uploaded original. Still avatars and covers are limited to 768 and 1,536 pixels per side respectively. Smaller images are never enlarged. Most stills are converted to WebP. Small PNGs may remain PNGs. Animated GIFs keep their animation, with a limit of 512 frames and 32 million pixels across all frames. Decode the response using its `Content-Type` and refresh the cache using the returned `version`.

For your own, a friend’s or a bot’s image, pass `avatar_version` or `cover_version` as the `v` query parameter, for example `GET /profiles/7/avatar?v=42`. Skip the image when its version is zero. Use a new URL when the version changes. A matching version allows private browser caching for 30 days within the current web session. API key requests, missing versions and mismatched versions receive `no-store`.

### Time and dates

`time_zone` accepts an IANA name or a fixed offset from `UTC-12` to `UTC+14`, such as `UTC+8`, `UTC-5` or `UTC+5:30`. An empty string follows the device. The web app converts messages to the viewer’s time zone. `show_time_zone` controls the suffix and defaults to enabled.

Set `time_format` to `24h` (default) or `12h` with AM and PM. The conversation list shows hours and minutes. Chat history and search results include dates.

The server assigns `sent_at` in Unix seconds for direct, model bot and device messages. Supply `time_zone` to record the time zone used when sending. If omitted, the server uses the account preference or leaves the field out when none is set. Earlier messages retain their original zone. Retrying an accepted message with the same `client_id` returns its existing record.

### Account settings and limits

Custom clients verify a key with `GET /me`. Signing in to the official web app requires the account ID, linked email, password and an email verification code. Change the account ID, email or password in the web app. A successful change signs out other web sessions, replaces the current session and revokes all Account API keys. Independent bot keys remain active. Calling `POST /auth/logout` with an Account API key revokes that key.

The official web app handles a one-time security check for sign-in, registration, password recovery, account deletion and credential changes. Use an Account API key for custom clients. A code request confirms receipt only. The response does not confirm account status, password validity or delivery. Complete sign-in with the code and password. If verification fails, request a fresh code.

Attempts to change an account ID, create an independent bot or change its ID are rate limited, including unavailable IDs. A conflict does not use up a successful profile change. On HTTP `429`, wait before retrying and follow `Retry-After` when present.

You can save a display name alongside credential changes in the web app. Updating the display name alone through `PATCH /me` keeps existing keys active.

The web app and API share rolling limits. Only successful changes count.

| Field | Maximum changes | Rolling window |
| --- | ---: | ---: |
| Display name (`name`) | 5 | 24 hours |
| Account ID (`account_id`) | 1 | 24 hours |
| Email (`email`) | 1 | 120 hours |
| Regular password change (`password`) | 3 | 24 hours |

If any field reaches its limit, the entire update fails with `429`. The `limits` array lists the affected fields and the next available time for each in UTC, formatted as RFC 3339.

```json
{"error":"修改次数已达上限","limits":[{"field":"account_id","retry_at":"2026-11-22T08:15:37Z"}]}
```

A general rate limit may return `429` with only an `error` field.

To reset a password from the sign-in page, submit `account_id` and `email` to `POST /auth/password-reset-code`. A syntactically valid request returns `204`. When the details match, the server emails a code to the linked address. The code lasts ten minutes and allows up to five verification attempts. Submit `account_id`, `email`, `code` and `new_password` to `POST /auth/password-reset`. Success returns `204` and invalidates existing sessions and Account API keys. Password resets have a separate limit from regular password changes.

### Send and format messages

Send a JSON body such as `{"body":"Hello 👋","client_id":"example-001"}`. Each message can contain up to 4,000 Unicode characters. Generate a unique `client_id` per message and reuse the same ID and content on retries.

For messages you send to friends or independent bots, and for model turns, the sending account receives `client_id` in the response, live event and history. Use it to match the first confirmation to the pending message, then merge copies by server `id`. A friend does not receive your `client_id`. The device endpoint still returns only the message ID, timestamp and optional time zone.

A friend can be offline when a message reaches their account. Only show a read receipt if both your `show_read` and the conversation’s `read_receipts` are true. Use the message’s `read` flag or the conversation’s `read_through` value.

`body` is a string containing plain text, emoji or Markdown, such as `{"body":"**Hello** from $x^2$","client_id":"example-002"}`. The server preserves markup, indentation and line breaks in both history and live events. The web app supports GitHub-style tables, `++underline++` and LaTeX. HTML tags appear as plain text. A custom client can render the same syntax or display the source.

For inline colors, use `[color=red]text[/color]`, `[color=blue]text[/color]`, `[color=green]text[/color]` or `[color=#A855F7]text[/color]`. The presets map to `#E53935`, `#3F83F7` and `#27864A`. Use six hex digits for custom colors and keep both tags on one line. The tags travel in `body`. Code blocks display them literally and have independent syntax highlighting.

For model bots, set `remark` and `stream_reply` when creating or editing the bot. A note can contain up to 80 characters. An empty string restores the default. When streaming is enabled, send `Accept: application/x-ndjson` with the message request. Each line contains a delta such as `{"delta":"…"}`, followed by a final record containing `turn`. An interrupted stream returns `error`. The server saves only completed replies.

## Manage bots

Each account can own up to seven model and independent bots combined. Creating another bot at the limit returns `409`. You can still edit or remove existing bots.

### Model bots

Only the owner can use a model bot. Create one with `POST /provider-bots`. Use `PATCH /provider-bots/{id}` to update its name, note, endpoint, model, prompt, provider key or streaming preference.

- `share_owner_name` and `share_owner_images` control access to the owner’s display name, avatar and cover. Both default to off. Images require a model that accepts image input.
- A new or edited `prompt` can contain up to 1,500 Unicode characters. An existing longer prompt can remain unchanged when updating other settings.
- Each request includes the bot’s name. The first turn includes a soonshe introduction, Markdown rules and any owner details approved for sharing. A model that accepts images receives the bot’s own avatar and cover on the next turn after they first become available or change. If the provider explicitly rejects images, the service retries with text.
- The server records which context it sent after saving a successful reply. Existing conversations receive any missing context on the next turn. Changing the model or endpoint, or enabling owner sharing again, reinitializes the context on the next turn. Retry a failed request with the same `client_id`. Profile data stays separate from `body` and the conversation history.
- The guide covers `++underline++`, LaTeX subscripts and superscripts such as `$H_2O$` and `$x^2$`, inline colors and other supported Markdown. An initialized conversation receives a new version of the guide only when available.

### Independent bots

Create or edit an independent bot with `PUT /web/local-bots/{id}`. Generate a stable UUID on the client, for example with `crypto.randomUUID()`, and reuse it for edits.

```json
{"name":"My bot","account_id":"myrobot","remark":"Optional note","stream_reply":false}
```

The public `account_id` accepts 1–17 English letters or digits. It is case-insensitive and must be unique across people and independent bots. A blank value on creation assigns an ID automatically. A blank value on update keeps the existing ID.

If the bot already has a key, changing its public ID invalidates that key immediately. The save response returns the new `key` once. Contacts and history remain intact. The owner controls `share_owner_name` and `share_owner_images`, both off by default.

Use `POST /web/local-bots/{id}/key` to create or rotate the `key` used by the [Bot API](bot-api.en.md). The owner automatically gets a conversation. The save response and `GET /web/bot-status` include its numeric `chat_id`. The owner exchanges messages at `/independent-contacts/{chat_id}/messages`. The bot program uses its own key to handle other users’ contact requests and conversations.

Use `GET /independent-contacts` in an account client to read the relationship, conversation ID, `kind: "independent"`, unread count and `remark`. The response omits empty notes and notes for pending requests.

Calling `DELETE /web/local-bots/{id}` for an independent bot you own deletes its cloud chat history, revokes its key and releases its public ID. Show that ID when asking the owner to confirm deletion.

### Bot images and display names

Use `/bot-images/{botType}/{id}/{kind}` to read, upload or remove a bot image. Choose the path according to who is making the request.

| Caller | `botType` | `id` | Access |
| --- | --- | --- | --- |
| Model bot owner | `provider` | Model bot ID | Read, upload, remove |
| Independent bot owner | `local` | UUID used at creation | Read, upload, remove |
| Approved contact | `independent` | Conversation ID | Read |

Use `avatar` or `cover` for `kind`. Send raw PNG, JPEG, WebP or GIF bytes in the `PUT` body. Images must be square and no larger than 2 MB. The [daily image limits](#avatars-and-profile-covers) apply separately per bot and image kind.

Both bot types accept `profile_name_color` in `#RRGGBB` format for the name below the avatar. Omit the field on update to keep its value or send an empty string to restore the default. Approved contacts can read the independent bot’s color with `GET /independent-contacts`.

## Incremental sync

Read `GET /web/events` with a streaming request that includes the `Authorization` header. The `friend-message`, `provider-turn`, `local-bot-message` and `independent-message` events carry new records. An `independent-partial` event contains `chat_id`, `client_id` and the full draft so far in `body`. Replace the draft when the final message with the same `client_id` arrives.

`GET /web/conversation-status` returns each friend’s `id` and `latest_id`. The latter is the most recent message ID from either side, or `0` for an empty conversation. Another device may already have marked a message as read. Check the cursor even when `unread` is zero.

1. Fetch the latest page with `GET /conversations/{id}/messages`. If it contains 80 messages, use the smallest ID as `before` to fetch the preceding page. Continue until you have saved the history. Store the largest ID from the first page as this conversation’s sync cursor.
2. When the client reopens, reconnects or polls, compare `latest_id` with the stored cursor. If it is higher, fetch `GET /conversations/{id}/messages?after=cursor` with the actual cursor value. Deduplicate by ID and advance the cursor only after saving each page. Continue until you reach `latest_id`.
3. Display live events immediately if desired. Leave the sync cursor unchanged when a single event arrives, so earlier missed messages can still be recovered.

A `contacts-changed` event signals a contact change, such as a new request. Refresh contacts, independent bots and read-only conversations. A `read-state` event signals that another client on the same account marked a conversation as read. Refresh the unread counts. Both events carry `{}`.

## Connect a device

Verify the sending account with `GET /device`, then call `POST /device/messages` using the same `SOONSHE_API_KEY` and [API base URL](#connect-to-the-api). Set `recipient_account_id` to a friend’s public account ID. Replace `friend7` and use a fresh `client_id` for each new message.

```sh
curl --fail-with-body \
  -H "Authorization: Bearer ${SOONSHE_API_KEY:?Set SOONSHE_API_KEY first}" \
  -H 'Content-Type: application/json' \
  -d '{"recipient_account_id":"friend7","body":"Device online","client_id":"esp32-example-001"}' \
  "$SOONSHE_API_BASE/device/messages"
```

Legacy device keys keep a fixed recipient. Omit `recipient_account_id` when sending with one. `GET /device` returns the linked `recipient`.

Follow the [ESP32 setup guide](examples/esp32-sender/README.en.md) to send a message with one press.

## HTTP status codes

| HTTP | Meaning |
| --- | --- |
| `200` | Read or update succeeded |
| `201` | Creation or delivery succeeded. Retrying an accepted message also succeeds |
| `204` | Success with an empty response body |
| `400` | Check the request format, parameters and message length |
| `401` | The device was signed out, or the key is missing, invalid, revoked or disabled |
| `403` | The key type or request origin is not allowed, or registration is paused |
| `404` | The record is missing or inaccessible to the caller |
| `409` | The conversation is unavailable, a `client_id` is already in use for different content, or the bot limit has been reached |
| `429` | A rate or usage limit has been reached. Wait before retrying |

Error responses include an `error` field. See [OpenAPI](openapi.json) for complete request and response schemas.

## Group chat beta

**Group chat is in beta.** To apply for permission to create groups, email [hello@soonshe.com](mailto:hello@soonshe.com). You don’t need beta access to join an existing group.

In the web app, open the group section in the contacts list. Select the group avatar to manage a group. Custom clients use a personal Account API key and the `/api/v1` prefix. Independent bot keys and recipient-restricted device keys cannot use these endpoints.

1. `GET /groups` returns `enabled`, `can_create` and `groups`. When disabled, hide group controls. Groups are preserved while access is paused. Show creation controls only when `can_create` is true. Owners keep control of existing groups if creation access is withdrawn.
2. `POST /groups` accepts `name` (1–32 characters), `account_id` (1–17 ASCII letters or digits, normalized to lowercase) and optional `searchable` (off by default). Group handles share a namespace with users and independent bots. Conflicts return `409` and count toward the limit of 20 attempts per account per 24 hours. Use the returned numeric `id` for `{id}` in paths.
3. `GET /groups/lookup?q=handle` finds a searchable group by exact handle. Send `POST /groups/{id}/members` with `action` and the fields below. `GET /groups/{id}` lists members. Owners also see pending requests and invitations.

| action | Additional field | Purpose |
| --- | --- | --- |
| `request` | Group handle in `account_id` | Request access to a searchable group and wait for approval |
| `request_friend` | Member’s numeric ID in `user` | Send a friend request to a fellow group member |
| `invite` | Friend’s handle in `account_id` | Owner invites a friend, including to a hidden group |
| `accept` | None | Accept an invitation |
| `approve` | Applicant’s numeric ID in `user` | Owner approves a request |
| `remove` | Target’s numeric ID in `user` | Owner removes a member, declines a request or revokes an invitation |
| `leave` | None | Leave, decline an invitation or withdraw a request. Owners cannot leave |

**Text messages.** Members send `POST /groups/{id}/messages` with `body` (1–4,000 Unicode characters, including Markdown and emoji) and optional `client_id` and `time_zone`. Reuse the client ID when retrying the same message. Attachments are unsupported. `GET` on the same path returns up to 80 messages in ascending ID order, including `sender_name` and `sender_account`. Use either `before` or `after` and optionally `q` for text search. `POST /groups/{id}/read` with `up_to` advances your own read cursor. A single blue check means your message was delivered. With read receipts enabled, a double blue check appears when at least one other member with receipts enabled reads it. Your own devices never count. The message’s `read` flag reflects this without identifying readers. Apply the inclusive ID pairs in `read_ranges` from `/groups` to your own cached messages.

**Sender avatars.** Match the message’s numeric `sender` to a member’s `id` from `GET /groups/{id}`. If `avatar_version` is positive, use `GET /groups/{id}/members/{user}/avatar?v={avatar_version}` with that member’s numeric ID as `{user}`. Both people must be current members, even if they are friends. This endpoint returns only the avatar. When `v` matches the current version, the browser can cache the image privately for 30 days within the signed-in web session. Requests with an API key or a missing or mismatched `v` receive `no-store`. Refresh the member list and update the image URL when the version changes. Show the sender’s initial if they have left, the version is zero, or the image fails to load. The web app shows an avatar beside every incoming group message, including consecutive messages from the same person. Your own messages have no avatar. Select an avatar to open the member’s profile and see their account ID.

**Friend requests.** Show “Add friend” only when `can_request_friend` is true. Send `POST /groups/{id}/members` with `action` set to `request_friend` and `user` set to the member’s numeric ID. Both accounts must still be members. The recipient must allow account ID search. Success (`204`) creates a pending request. Use `GET /contacts` to track it and `PATCH /contacts/{id}` to accept an incoming request. If the relationship has changed (`409`), refresh your contacts. Sharing a group does not grant access to private cover images.

**Sync.** The `groups-changed` event on `GET /web/events` carries no message content. On notification or reconnect, refresh `/groups` and fetch new messages for entries with `status=member`. Scope the cache to the account, group and `membership`. Clear stale records when membership ends or changes. Each new membership sees only messages sent after joining.

**Group profile.** Owners send both `name` and `searchable` to `PATCH /groups/{id}`. Members can read `avatar` or `cover` with `GET /groups/{id}/images/{kind}`. Owners can `PUT` raw square JPEG, PNG, WebP or GIF images up to 3 MB, with two successful uploads per group and kind per day in Beijing time. Use `DELETE` on the same path to remove an image. Images are for group profiles only.

**Disbanding.** When an owner calls `DELETE /groups/{id}`, the group, memberships, profile images and messages are permanently deleted. The handle becomes available again. Creating a new group still requires permission. Reusing a handle never restores the old group.
