import { useState } from 'react';
import { AudioLines, SlidersHorizontal } from 'lucide-react';
import { bootNumber, isFresh, isThreshold, MAX_COUNT } from './shadow.js';

const PENDING = 'Waiting for STM32 confirmation';

function commandStatus(kind, request, sample, now, fresh) {
  if (!request) return null;
  if (!sample || !fresh) return 'Waiting for fresh telemetry to confirm';
  if (bootNumber(sample.boot) !== request.boot) return 'Request was for a previous ESP32 boot';
  const applied = kind === 'threshold'
    ? sample.thresholdAppliedId === request.id
      && sample.lightThreshold === request.lightThreshold
      && sample.temperatureThreshold === request.temperatureThreshold
    : sample.buzzerAppliedId === request.id;
  if (applied) return kind === 'threshold' ? 'Thresholds confirmed by STM32' : 'Buzzer test confirmed by STM32';
  if (now >= request.expires * 1000) return 'Request expired without STM32 confirmation';
  return PENDING;
}

function ThresholdField({ label, tone, applied, value, disabled, onChange }) {
  return (
    <div className="grid min-w-0 gap-1 text-sm">
      <label className="grid gap-1">
        <span className={tone}>{label} threshold</span>
        <input className="threshold-input" type="number" min="1" max={MAX_COUNT} step="1" required
          inputMode="numeric" value={value} disabled={disabled}
          onChange={(event) => onChange(event.target.value)} />
      </label>
      <p className="text-secondary">Applied <span className="font-mono">{applied ?? '—'}</span> counts</p>
    </div>
  );
}

export function DeviceControls({ mode, configured, sample, now, online }) {
  const [draft, setDraft] = useState({});
  const [requests, setRequests] = useState({});
  const [errors, setErrors] = useState({});
  const [sending, setSending] = useState(null);
  const fresh = online && isFresh(sample?.time, now);
  const deviceReady = sample?.rawMode && !sample.simulated && bootNumber(sample.boot) !== null;
  const canControl = mode === 'live' && configured && fresh && deviceReady;
  const hasSplitThresholds = sample?.splitThresholds === true
    && isThreshold(sample.lightThreshold) && isThreshold(sample.temperatureThreshold);
  const canSetThresholds = canControl && hasSplitThresholds;
  const canBuzz = canControl && sample?.buzzerSupported === true;
  const light = draft.light ?? sample?.lightThreshold ?? '';
  const temperature = draft.temperature ?? sample?.temperatureThreshold ?? '';
  const lightThreshold = Number(light);
  const temperatureThreshold = Number(temperature);
  const validThresholds = isThreshold(lightThreshold) && isThreshold(temperatureThreshold);
  const thresholdRequest = requests.threshold ?? sample?.thresholdRequest;
  const buzzerRequest = requests.buzzer ?? sample?.buzzerRequest;
  const thresholdStatus = commandStatus('threshold', thresholdRequest, sample, now, fresh);
  const buzzerStatus = commandStatus('buzzer', buzzerRequest, sample, now, fresh);
  const thresholdsLocked = !canSetThresholds || sending !== null || thresholdStatus === PENDING;

  let availability = '';
  if (mode === 'demo') availability = 'Switch to Live to control the device';
  else if (!configured) availability = 'Configure NETPIE to enable device controls';
  else if (!fresh) availability = 'Controls become available when fresh telemetry arrives';
  else if (!deviceReady) availability = 'Controls require live ADC readings from the device';

  async function send(kind, thresholds) {
    setSending(kind);
    setErrors((current) => ({ ...current, [kind]: null }));
    try {
      const response = await fetch('/netpie/command', {
        method: 'POST',
        headers: { 'Content-Type': 'application/json' },
        signal: AbortSignal.timeout(12_000),
        body: JSON.stringify({ kind, ...thresholds, boot: sample.boot }),
      });
      const result = await response.json();
      if (!response.ok) throw new Error(result.error);
      setRequests((current) => ({ ...current, [kind]: { ...result, ...thresholds } }));
      if (kind === 'threshold') setDraft({});
    } catch (error) {
      const message = error.name === 'TimeoutError' || error instanceof TypeError
        ? 'Delivery could not be confirmed. Check the command status before retrying'
        : error.message;
      setErrors((current) => ({ ...current, [kind]: message }));
    } finally {
      setSending(null);
    }
  }

  return (
    <section id="controls" className="panel px-5 py-5 sm:px-6 sm:py-6" aria-labelledby="control-title">
      <div className="flex flex-wrap items-baseline justify-between gap-x-4 gap-y-1">
        <h2 id="control-title" className="section-title">Device controls</h2>
        {availability && <p className="text-sm text-secondary">{availability}</p>}
      </div>
      <div className="mt-4 grid gap-5 lg:grid-cols-[minmax(0,3fr)_minmax(0,2fr)]">
        <form className="control-group" onSubmit={(event) => {
          event.preventDefault();
          if (!thresholdsLocked && validThresholds) send('threshold', { lightThreshold, temperatureThreshold });
        }}>
          <h3 className="control-heading"><SlidersHorizontal size={16} aria-hidden="true" /> Alarm thresholds</h3>
          <div className="grid grid-cols-[repeat(auto-fit,minmax(min(100%,10rem),1fr))] gap-3">
            <ThresholdField label="Light" tone="light" applied={sample?.lightThreshold} value={light}
              disabled={thresholdsLocked} onChange={(value) => setDraft((current) => ({ ...current, light: value }))} />
            <ThresholdField label="Temperature input" tone="temperature" applied={sample?.temperatureThreshold}
              value={temperature} disabled={thresholdsLocked}
              onChange={(value) => setDraft((current) => ({ ...current, temperature: value }))} />
          </div>
          <div>
            <button className="control-button" type="submit" disabled={thresholdsLocked || !validThresholds}>
              {sending === 'threshold' ? 'Sending…' : 'Apply both thresholds'}
            </button>
          </div>
          <div className="text-sm text-secondary" role="status">
            {errors.threshold ?? (canControl && !hasSplitThresholds
              ? 'Separate thresholds require V6 firmware'
              : thresholdStatus
                ? `Light ${thresholdRequest.lightThreshold} · Temperature ${thresholdRequest.temperatureThreshold} counts · ${thresholdStatus}`
                : '1–4095 ADC counts each. STM32 reset restores both to 500')}
          </div>
        </form>
        <div className="control-group">
          <h3 className="control-heading"><AudioLines size={16} aria-hidden="true" /> Buzzer test</h3>
          <p className="text-sm text-secondary">
            {fresh && sample?.buzzerActive ? 'Test pulse was active in the latest sample' : 'Trigger a one-second pulse on the device'}
          </p>
          <div>
            <button className="control-button" type="button"
              disabled={!canBuzz || sending !== null || buzzerStatus === PENDING}
              onClick={() => send('buzzer')}>
              {sending === 'buzzer' ? 'Sending…' : 'Sound buzzer for 1 second'}
            </button>
          </div>
          <div className="text-sm text-secondary" role="status">
            {errors.buzzer ?? buzzerStatus ??
              (canControl && !sample.buzzerSupported ? 'The current firmware does not support the test' : 'The sensor alarm continues independently')}
          </div>
        </div>
      </div>
    </section>
  );
}
