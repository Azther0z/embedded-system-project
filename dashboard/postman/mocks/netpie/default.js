const http = require('http');

function json(response, status, data) {
  response.writeHead(status, { 'Content-Type': 'application/json' });
  response.end(JSON.stringify({ status, data }));
}

const path = '/v2/device/shadow/data';
const server = http.createServer(async (request, response) => {
  if (request.url !== path) return json(response, 501, {});
  if (request.headers.authorization !== 'Device fixture:fixture') return json(response, 401, {});
  // @endpoint PUT /v2/device/shadow/data
  if (request.method === 'PUT') {
    const { data } = request.body;
    const fields = Object.keys(data ?? {});
    if (fields.length !== 1) return json(response, 400, {});
    const [field] = fields;
    const match = field === 'threshold_request'
      ? /^SET=(\d+),LIGHT=([1-9]\d{0,3}),TEMP=([1-9]\d{0,3}),BOOT=42,EXPIRES=(\d+)$/.exec(data[field])
      : field === 'buzzer_request'
        ? /^BUZZ=(\d+),MS=1000,BOOT=42,EXPIRES=(\d+)$/.exec(data[field])
        : null;
    const remaining = Number(match?.at(-1)) - Math.floor(Date.now() / 1000);
    if (!match || remaining <= 0 || remaining > 30 || Number(match[1]) === 0 ||
        (field === 'threshold_request' && (Number(match[2]) > 4095 || Number(match[3]) > 4095))) {
      return json(response, 400, {});
    }
    await pm.state.set(`room-guard-${field}`, data[field]);
    return json(response, 200, {});
  }

  // @endpoint GET /v2/device/shadow/data
  if (request.method === 'GET') {
    const thresholdRequest = await pm.state.get('room-guard-threshold_request');
    const buzzerRequest = await pm.state.get('room-guard-buzzer_request');
    return json(response, 200, {
      light_raw: 346,
      temperature_raw: 238,
      temperature_mode: 'raw',
      simulated: false,
      alarm: false,
      sequence: Math.floor(Date.now() / 1000) % 1000,
      sample_unix_ms: Date.now(),
      boot_id: '0000002a',
      threshold_request: thresholdRequest,
      threshold_applied: null,
      split_thresholds_supported: true,
      light_threshold_applied: thresholdRequest ? Number(/LIGHT=(\d+)/.exec(thresholdRequest)[1]) : 500,
      temperature_threshold_applied: thresholdRequest ? Number(/TEMP=(\d+)/.exec(thresholdRequest)[1]) : 500,
      threshold_command_applied: thresholdRequest ? Number(/^SET=(\d+)/.exec(thresholdRequest)[1]) : 0,
      buzzer_supported: true,
      buzzer_request: buzzerRequest,
      buzzer_command_applied: buzzerRequest ? Number(/^BUZZ=(\d+)/.exec(buzzerRequest)[1]) : 0,
      buzzer_test_active: false,
    });
  }

  return json(response, 501, {});
});

server.listen(process.env.PORT || 4500);
