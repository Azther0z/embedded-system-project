# Room Guard dashboard

A Next.js App Router and Tailwind version of the [NETPIE dashboard widget](../docs/netpie-status-widget.html). It displays both EMA10 inputs, the reported alarm, sample freshness and up to 90 samples per session. The chart shows the STM32's applied light and temperature limits.

## Run locally

Use Node.js 22 or newer.

```sh
npm ci
npm run dev
```

Open [localhost:3000](http://localhost:3000). Demo mode uses local simulated readings. Live mode requires the Room Guard device's NETPIE Client ID and Token in `.env.local` or the existing `.env`. Use `.env.example` as the template. Restart Next.js after changing the environment. The credentials are used by the server.

In **Sensor history**, set **Count scale** to **Fit readings** to zoom in on the current time window, or choose **Custom** and apply a minimum and maximum from 0 to 4095. **Auto** keeps the active alarm limits in view. Scale changes apply only to the chart.

Live controls require fresh telemetry and compatible firmware. Edit the light and temperature thresholds from 1 to 4095 ADC counts and apply both in one request. The fields start from the applied limits and preserve edits during telemetry updates. The dashboard confirms a threshold request when the STM32 reports both values and the matching command ID. The one-second buzzer test is available on V5/V6 firmware. Requests expire after 30 seconds. Resetting the STM32 restores both limits to 500. See the [firmware control guide](../docs/cloud-control.md).

Run `npm run build` followed by `npm start` for the local production build. Both run commands bind to localhost. If you deploy the dashboard, put the entire app behind authenticated access before exposing the device feed and controls.

## Browser-to-server contract

- `GET /netpie/shadow` returns the NETPIE Shadow as `{ data }`. It returns 503 when unconfigured and 502 on an upstream failure. Responses are uncached.
- `POST /netpie/command` accepts JSON `{ kind: "threshold", lightThreshold, temperatureThreshold, boot }` or `{ kind: "buzzer", boot }`, with `boot` set to the hexadecimal boot ID from the latest sample. The server verifies the same origin, reloads the live Shadow, checks the boot, freshness and firmware support, and writes the appropriate fixed Shadow command. A 202 response contains `{ id, boot, expires }`. Status 400 means invalid input, 403 means a non-matching origin, 409 means the device state prevents the command, 503 means unconfigured, and 502 means an upstream read or write failed. A failed write can be ambiguous, so use the reported request and confirmation status before trying again.

## Test commands without hardware

After building the dashboard, start the local simulation and a fixture-only dashboard server in separate terminals:

```sh
postman simulation run postman/simulations/netpie.sim.yaml --port 4181 --no-history
```

```sh
NETPIE_CLIENT_ID=fixture NETPIE_TOKEN=fixture \
NODE_OPTIONS='--import=./postman/route-to-simulation.mjs' npm start -- --port 4182
```

Then run the [local checks](postman/collections/Room%20Guard%20Local%20Checks):

```sh
postman collection run 'postman/collections/Room Guard Local Checks'
```

Design method informed by [Unslop](https://heydamir.design/unslop) by Damir Sokolovsky.
