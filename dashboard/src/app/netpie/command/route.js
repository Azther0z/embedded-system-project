import { randomInt } from 'node:crypto';
import { netpieConfigured, readShadow, writeShadow } from '../../../netpie.js';
import { bootNumber, isFresh, isThreshold } from '../../../shadow.js';

function fail(status, error) {
  return Response.json({ error }, { status });
}

export async function POST(request) {
  // Next can normalize the URL hostname to localhost even for an incoming 127.0.0.1 request.
  const { protocol } = new URL(request.url);
  const host = request.headers.get('host');
  if (!host || request.headers.get('origin') !== `${protocol}//${host}`) {
    return fail(403, 'Open the dashboard to request a device command');
  }
  if (!netpieConfigured()) return fail(503, 'NETPIE credentials are missing');

  const input = await request.json().catch(() => null);
  const boot = bootNumber(input?.boot);
  const threshold = input?.kind === 'threshold';
  const validCommand = threshold
    ? isThreshold(input.lightThreshold) && isThreshold(input.temperatureThreshold)
    : input?.kind === 'buzzer';
  if (boot === null || !validCommand) {
    return fail(400, 'Invalid device command');
  }

  let shadow;
  try {
    shadow = await readShadow();
  } catch {
    return fail(502, 'Could not verify the current device state');
  }
  const now = Date.now();
  if (bootNumber(shadow.boot_id) !== boot || !isFresh(shadow.sample_unix_ms, now)) {
    return fail(409, 'Wait for a fresh sample from the current device');
  }
  const supported = threshold
    ? shadow.split_thresholds_supported === true && isThreshold(shadow.light_threshold_applied)
      && isThreshold(shadow.temperature_threshold_applied)
    : shadow.buzzer_supported === true;
  if (shadow.temperature_mode !== 'raw' || shadow.simulated || !supported) {
    return fail(409, 'This device sample does not support the requested control');
  }

  const id = randomInt(1, 2 ** 32);
  const expires = Math.floor(now / 1000) + 30;
  const scope = `BOOT=${boot},EXPIRES=${expires}`;
  const [field, command] = threshold
    ? ['threshold_request', `SET=${id},LIGHT=${input.lightThreshold},TEMP=${input.temperatureThreshold},${scope}`]
    : ['buzzer_request', `BUZZ=${id},MS=1000,${scope}`];
  try {
    await writeShadow(field, command);
    return Response.json({ id, boot, expires }, { status: 202 });
  } catch {
    return fail(502, 'Delivery could not be confirmed. Check the command status before retrying');
  }
}
