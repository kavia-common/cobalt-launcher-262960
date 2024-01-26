# cobalt-launcher
Cobalt launcher application that starts cobalt and exposes a websocket RPC interface for minimal control.

## Running cobalt-launcher
All parameters passed to cobalt-launcher are passed to cobalt main. To start for example with youtube kids:
> ./cobalt-launcher --url=https://www.youtube.com/tv/kids

By default the websocket server will listen on TCP port **10111**. Set environment var "COBALT_WS_PORT" to change that default port.

If you don't need the websocket interface and only care about launching cobalt then you can disable the interface by setting environment var "COBALT_WS_PORT" to 0.

## JSON websocket interface
JSON interface schema and docs: see ./docs/ subdir. 
### example: Register and receive events
> wscat -c ws://127.0.0.1:10111/jsonrpc  -x '{"jsonrpc":"2.0","id":1,"method":"org.rdk.cobalt.1.register", "params": { "event": "StateEvent", "id": "events.1"  } }' -w 1000

### example: Suspend/Resume/Stop cobalt
> wscat -c ws://127.0.0.1:10111/jsonrpc  -x '{"jsonrpc":"2.0","id":1,"method":"org.rdk.cobalt.1.suspend" }'
>
> wscat -c ws://127.0.0.1:10111/jsonrpc  -x '{"jsonrpc":"2.0","id":1,"method":"org.rdk.cobalt.1.resume" }'
>
> wscat -c ws://127.0.0.1:10111/jsonrpc  -x '{"jsonrpc":"2.0","id":1,"method":"org.rdk.cobalt.1.stop" }'
>
> wscat -c ws://127.0.0.1:10111/jsonrpc  -x '{"jsonrpc":"2.0","id":1,"method":"org.rdk.cobalt.1.focus", "params":{"focus":true}}'
>
> wscat -c ws://127.0.0.1:10111/jsonrpc  -x '{"jsonrpc":"2.0","id":1,"method":"org.rdk.cobalt.1.focus", "params":{"focus":false}}'
>
