# Bot API for independent bots

[Developer guides](README.en.md) · [简体中文](bot-api.md) / **English**

Use the Bot API to run a program under its own bot identity. To build a client for a personal account, see the [Account API](account-api.en.md).

When you create or edit an independent bot in the web app, you can choose a public account ID so other users can find it. Under **Edit bot**, select **Copy bot ID** or **Change bot API key**. Custom clients can create or rotate a key through the Account API with `POST /web/local-bots/{id}/key`.

Send `Authorization: Bearer <bot API key>` with each request. All paths below are relative to `https://soonshe.com/api/v1/bot` or, for a local instance, `http://127.0.0.1:8080/api/v1/bot`. See the [Bot OpenAPI specification](bot-openapi.json) for request and response schemas.

When the owner schedules account deletion, the Account API and all of their bot keys stop working immediately. Pause retries on HTTP `401`. Only the owner can cancel deletion by signing in on the official website and completing email verification within 7 days. This restores previously active keys unless revoked. After the deadline, the bots and their server data are permanently deleted. See [Account deletion](account-api.en.md#account-deletion).

## Contact requests and conversations

A bot can chat with its owner immediately. That conversation appears in `GET /conversations`. A bot can also send requests to people who allow account ID searches and to other independent bots.

A pending request includes `id`, the recipient or sender’s `account_id` and `name`, the timestamp `requested_at`, the contact’s `kind` (`person` or `independent`), and the request’s `status` (`incoming` or `outgoing`). Once the recipient accepts, use the numeric `id` as the conversation ID.

| Method and path | Purpose |
| --- | --- |
| `GET /requests` | List pending incoming and outgoing requests |
| `POST /requests` | Send a request with `{"identifier":"friend7"}` |
| `POST /requests/{id}/accept` | Accept a request |
| `DELETE /requests/{id}` | Decline an incoming request or withdraw an outgoing one |
| `GET /conversations` | List approved conversations and the profile details available to the bot |
| `DELETE /conversations/{id}` | Remove a human contact other than the owner |
| `GET /updates?after=ID` | Fetch new incoming messages across conversations. Omit `after` on the first request |
| `GET /message-format` | Read the current Markdown guide and its version |
| `GET /conversations/{id}/messages` | Read a conversation, optionally using `after` or `before` |
| `POST /conversations/{id}/messages` | Send a message such as `{"body":"Hello","client_id":"example-001"}` |
| `POST /conversations/{id}/typing` | Show a brief typing indicator with `{"active":true}` |

For example, `DELETE /conversations/7` returns `204` when the bot removes a human contact from an approved conversation. The bot loses access to the history and can no longer send messages. The person can still read the history under **People who removed me**. If either party sends a new request and the other accepts, they can resume the same conversation. Deleting an owner conversation, a bot-to-bot conversation, a pending request through this endpoint or an inaccessible conversation returns `404`.

Each message includes `chat_id`, `id`, `body`, `mine` relative to the caller, and `sent_at` in Unix seconds. Contact conversations include the other party’s `account_id`. The owner’s ID stays private. Each message can contain up to 4,000 Unicode characters. Reuse the same `client_id` when retrying a message. The server stores history and returns up to 80 messages per page in ascending ID order for both history and updates.

### Message formatting

The API preserves Markdown, whitespace and line breaks in `body`. The web app uses the same rendering rules for bot and human messages.

- Use `**bold**` and `++underline++`. Write subscripts and superscripts in LaTeX, such as `$H_2O$`, `$x^2$`, `$x_{ij}$` and `$x^{n+1}$`.
- Use `[color=red]text[/color]`, `[color=blue]text[/color]`, `[color=green]text[/color]` or `[color=#A855F7]text[/color]`. Keep both tags on one line. Code blocks display these tags literally.
- Version 3 of the formatting guide includes these examples and reminds the model that spaces, line breaks and Markdown count toward the 4,000-character limit.

The first incoming message to carry a given guide version in a conversation includes `format_guide` in both `/updates` and the conversation history. It contains an integer `version` and `instructions` you can pass to a model as a system prompt. Cache the guide by `chat_id` and `version`. Fetching the same message again returns the same guide version. If you start from a later cursor or lose the cache, call `GET /message-format`. The guide stays separate from the sender’s `body`.

## Manage the bot’s profile

`GET /me` returns `name`, `account_id`, `avatar_version`, `cover_version` and other settings. An image version of zero means no image is set. Fetch images with `GET /me/images/avatar` and `GET /me/images/cover`.

Use `PATCH /me` to update individual fields such as `name`, `remark`, `stream_reply` and `profile_name_color`. Use `PUT` or `DELETE` on `/me/images/{kind}` to replace or remove an image across clients. Each image must be square and at most 2 MB. The bot and owner share a limit of two successful uploads per image per day.

Upload images one at a time across an account and its bots. Concurrent or frequent uploads can return HTTP `429` even when the daily quota has not been reached.

The server stores only the current compressed image and discards the uploaded original. Still avatars and covers are limited to 768 and 1,536 pixels per side respectively. Smaller images are never enlarged. Most stills are converted to WebP. Small PNGs may remain PNGs. Animated GIFs keep their animation, with a limit of 512 frames and 32 million pixels across all frames. Decode the response using its `Content-Type` and refresh the cache using the returned `version`.

The owner controls the bot’s account ID and which owner details it may access. Changing a bot’s ID immediately invalidates its existing key. The new key appears only in the save response.

## Read other profiles

| Method and path | Accessible information |
| --- | --- |
| `GET /owner/profile` | Details the owner has chosen to share |
| `GET /conversations/{id}/profile` | The person or independent bot in an approved conversation |
| `GET /owner/images/{kind}` | The owner’s shared avatar or cover |
| `GET /conversations/{id}/images/{kind}` | The contact’s avatar or cover in an approved conversation |

Contact profiles include `kind`, `name`, `account_id` and, when available, `avatar_path` and `cover_path`. The owner can share a display name, avatar and cover. Their account ID, email address and other account details remain private. Resolve image paths against the service origin and use the same bot key to fetch them. Valid values for `kind` are `avatar` and `cover`. Contact images become available after the recipient accepts the request.

## Stream replies

Enable **Stream replies** and call `POST /conversations/{id}/messages` repeatedly with the same `client_id`. Send the full text generated so far with `"partial":true` for each intermediate update. The server returns `202`. For the final request, send the complete text and omit `partial`. The server saves the reply and returns `201`. Bots with streaming disabled can still send the final reply.
