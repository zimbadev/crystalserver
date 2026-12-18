# ext-example

A minimal extension, built only with `-DFEATURE_EXTENSIONS=ON`.

It counts the experience gained and the trade requests since the server started, through two typed event
subscriptions (`playerOnGainExperience`, `playerOnTradeRequest`), exposes the counters to Lua as
`ExtExample.getStats()` and ships the talkaction `!extexample`.

| Piece | Where |
|---|---|
| Entry point `AddExtension_ext_example` | `src/ext_example.cpp` |
| `onStartup`: reads `greeting` from `extensions/ext-example/config.lua` | `src/ext_example.cpp` |
| Two event subscriptions (a notify event, a check event that never refuses) | `src/ext_example.cpp` |
| `onLuaInit`: registers the `ExtExample` table | `src/ext_example.cpp` |
| `onShutdown`: logs the totals | `src/ext_example.cpp` |
| Talkaction `!extexample` | `data/scripts/talkactions/ext_example.lua` |

Configuration: copy `config.lua.dist` to `config.lua` in this folder (ignored by git, like the server's own
`config.lua`). Without it the default greeting is used. The server's `config.lua` holds no ext-example key.

Expected log lines:

```
[extensions] loaded: ext-example
[ext-example] started, greeting: "Hello from ext-example"
...
[ext-example] stopped: experience=1234, tradeRequests=0
```
