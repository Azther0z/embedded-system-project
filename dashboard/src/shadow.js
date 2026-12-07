export const DEFAULT_THRESHOLD = 500;
export const STALE_MS = 10_000;
export const MAX_COUNT = 4095;
const BOOT_ID = /^[0-9a-f]{8}$/i;
const REQUEST = {
  threshold: /^SET=(\d+),LIGHT=(\d+),TEMP=(\d+),BOOT=(\d+),EXPIRES=(\d+)$/,
  buzzer: /^BUZZ=(\d+),MS=1000,BOOT=(\d+),EXPIRES=(\d+)$/,
};

export function isThreshold(value) {
  return Number.isInteger(value) && value >= 1 && value <= MAX_COUNT;
}

export function bootNumber(value) {
  return typeof value === 'string' && BOOT_ID.test(value) ? Number.parseInt(value, 16) : null;
}

export function isFresh(time, now) {
  return Number.isSafeInteger(time) && time > 0 && time <= now && now - time <= STALE_MS;
}

export function parseRequest(kind, value) {
  if (typeof value !== 'string') return null;
  const match = REQUEST[kind].exec(value);
  if (!match) return null;
  const [, id, ...parts] = match.map(Number);
  const [boot, expires] = parts.slice(-2);
  const request = { id, boot, expires };
  if (kind === 'buzzer') return request;
  const [lightThreshold, temperatureThreshold] = parts;
  if (!isThreshold(lightThreshold) || !isThreshold(temperatureThreshold)) return null;
  return { ...request, lightThreshold, temperatureThreshold };
}
