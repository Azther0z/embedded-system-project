import { useEffect, useState } from 'react';

import { DEFAULT_THRESHOLD, isThreshold, parseRequest, STALE_MS } from './shadow.js';

export const HISTORY_LIMIT = 90;

function adcCount(value) {
  return Number.isInteger(value) && value >= 0 && value <= 4095 ? value : null;
}

export function readShadow({ data } = {}) {
  if (!data || !Number.isSafeInteger(data.sample_unix_ms) || data.sample_unix_ms <= 0) {
    return null;
  }
  return {
    time: data.sample_unix_ms,
    sequence: Number.isSafeInteger(data.sequence) ? data.sequence : null,
    boot: data.boot_id,
    light: data.light_fault ? null : adcCount(data.light_raw),
    temperature: data.temperature_fault || data.temperature_mode !== 'raw'
      ? null : adcCount(data.temperature_raw),
    lightFault: data.light_fault === true,
    temperatureFault: data.temperature_fault === true,
    alarm: typeof data.alarm === 'boolean' ? data.alarm : null,
    simulated: data.simulated === true,
    rawMode: data.temperature_mode === 'raw',
    splitThresholds: data.split_thresholds_supported === true,
    lightThreshold: isThreshold(data.light_threshold_applied) ? data.light_threshold_applied : null,
    temperatureThreshold: isThreshold(data.temperature_threshold_applied) ? data.temperature_threshold_applied : null,
    thresholdRequest: parseRequest('threshold', data.threshold_request),
    thresholdAppliedId: data.threshold_command_applied,
    buzzerSupported: data.buzzer_supported === true,
    buzzerRequest: parseRequest('buzzer', data.buzzer_request),
    buzzerAppliedId: data.buzzer_command_applied,
    buzzerActive: data.buzzer_test_active === true,
  };
}

function appendSample(history, sample, now) {
  const last = history.at(-1);
  if (last && last.boot !== sample.boot) history = [];
  const age = now - sample.time;
  if (age < 0 || age > STALE_MS) return history;
  const latest = history.at(-1);
  if (latest && (latest.time >= sample.time ||
      (latest.sequence !== null && latest.sequence === sample.sequence))) return history;
  return [...history.slice(1 - HISTORY_LIMIT), sample];
}

const lightSteps = [305, 325, 314, 383, 405, 389, 538, 598, 571, 416, 357, 375, 342, 320];
const temperatureSteps = [190, 207, 226, 212, 268, 282, 317, 309, 283, 269, 293, 258, 235, 207];

function demoCount(steps, index, phase) {
  const step = Math.floor(index / 5);
  const start = steps[step % steps.length];
  const end = steps[(step + 1) % steps.length];
  return Math.round(start + (end - start) * (index % 5) / 5 + Math.sin(index * 2.4 + phase) * 9);
}

function demoSample(index, time) {
  const light = demoCount(lightSteps, index, 0);
  const temperature = demoCount(temperatureSteps, index, 2);
  return {
    time, light, temperature,
    boot: 'demo',
    sequence: 110 + index,
    alarm: Math.max(light, temperature) >= DEFAULT_THRESHOLD,
    lightThreshold: DEFAULT_THRESHOLD,
    temperatureThreshold: DEFAULT_THRESHOLD,
    simulated: true,
    rawMode: true,
  };
}

function demoFeed(now) {
  const history = Array.from({ length: 61 }, (_, index) =>
    demoSample(index, now - (60 - index) * 1000));
  return { sample: history.at(-1), history, error: false };
}

const emptyFeed = { sample: null, history: [], error: false };

export function useTelemetry(mode, configured, initialNow) {
  const [now, setNow] = useState(initialNow);
  const [feed, setFeed] = useState(() => mode === 'demo' ? demoFeed(now) : emptyFeed);

  useEffect(() => {
    const clock = setInterval(() => setNow(Date.now()), 500);
    return () => clearInterval(clock);
  }, []);

  useEffect(() => {
    if (mode === 'demo') {
      const timer = setInterval(() => {
        const time = Date.now();
        setNow(time);
        setFeed(({ sample, history }) => {
          const next = demoSample(sample.sequence - 109, time);
          return { sample: next, history: appendSample(history, next, time), error: false };
        });
      }, 1000);
      return () => clearInterval(timer);
    }
    if (!configured) return;

    let active = true;
    let timer;
    const controller = new AbortController();

    async function poll() {
      try {
        const response = await fetch('/netpie/shadow', {
          cache: 'no-store',
          signal: AbortSignal.any([controller.signal, AbortSignal.timeout(6500)]),
        });
        if (!response.ok) throw new Error('Shadow request failed');
        const envelope = await response.json();
        if (!envelope?.data || typeof envelope.data !== 'object' || Array.isArray(envelope.data)) {
          throw new Error('Unexpected Shadow response');
        }
        const sample = readShadow(envelope);
        if (!active) return;
        const receivedAt = Date.now();
        setNow(receivedAt);
        setFeed((previous) => ({
          sample: sample ?? previous.sample,
          history: sample ? appendSample(previous.history, sample, receivedAt) : previous.history,
          error: false,
        }));
      } catch {
        if (active) setFeed((previous) => ({ ...previous, error: true }));
      } finally {
        if (active) timer = setTimeout(poll, 2500);
      }
    }

    poll();
    return () => {
      active = false;
      clearTimeout(timer);
      controller.abort();
    };
  }, [mode, configured]);

  return { ...feed, now, age: feed.sample ? now - feed.sample.time : null };
}
