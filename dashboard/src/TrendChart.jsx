import { useEffect, useMemo, useRef, useState } from 'react';
import { Activity, ChevronDown } from 'lucide-react';
import { MAX_COUNT, STALE_MS } from './shadow.js';

const ranges = [
  { label: '30 s', seconds: 30 },
  { label: '60 s', seconds: 60 },
  { label: 'All', seconds: null },
];

const series = [
  { key: 'light', label: 'Light', style: 'trace-light', css: '--light' },
  { key: 'temperature', label: 'Temperature input', style: 'trace-temp', css: '--temperature' },
];

const sampleTime = new Intl.DateTimeFormat(undefined, { timeStyle: 'medium' });

function automaticScale(readings, lightThreshold, temperatureThreshold) {
  const peak = Math.max(0, lightThreshold ?? 0, temperatureThreshold ?? 0, ...readings);
  if (peak <= 700) return { min: 0, max: 800, ticks: [800, 600, 400, 200, 0] };
  if (peak <= 1800) return { min: 0, max: 2000, ticks: [2000, 1500, 1000, 500, 0] };
  return { min: 0, max: MAX_COUNT, ticks: [MAX_COUNT, 3000, 2000, 1000, 0] };
}

function fitReadings(readings) {
  const lowest = Math.min(...readings);
  const highest = Math.max(...readings);
  const padding = Math.max(5, Math.ceil((highest - lowest) * 0.1));
  return { min: Math.max(0, lowest - padding), max: Math.min(MAX_COUNT, highest + padding) };
}

function rangeTicks({ min, max }) {
  const intervals = Math.min(4, max - min);
  return Array.from({ length: intervals + 1 }, (_, index) =>
    Math.round(max - (max - min) * index / intervals));
}

function isOutside(value, { min, max }) {
  return value < min || value > max;
}

function paint(canvas, samples, end, span, scale, thresholds) {
  const { min, max, ticks } = scale;
  const { width, height } = canvas.getBoundingClientRect();
  if (!width || !height) return;
  const ratio = window.devicePixelRatio || 1;
  canvas.width = Math.round(width * ratio);
  canvas.height = Math.round(height * ratio);
  const context = canvas.getContext('2d');
  context.setTransform(ratio, 0, 0, ratio, 0, 0);
  const colors = getComputedStyle(canvas);
  const x = (time) => width - 4 - (end - time) * (width - 8) / span;
  const y = (value) => 1 + (height - 2) * (1 - (value - min) / (max - min));

  context.strokeStyle = colors.getPropertyValue('--grid');
  context.lineWidth = 1;
  context.beginPath();
  for (const tick of ticks) {
    context.moveTo(0, y(tick));
    context.lineTo(width, y(tick));
  }
  for (let index = 0; index <= 6; index += 1) {
    const position = 0.5 + (width - 1) * index / 6;
    context.moveTo(position, 0);
    context.lineTo(position, height);
  }
  context.stroke();

  for (const [index, { key, css }] of series.entries()) {
    const threshold = thresholds[key];
    if (threshold === null || isOutside(threshold, scale)) continue;
    context.strokeStyle = colors.getPropertyValue(css);
    // Offset coincident limits so both channel colors stay visible.
    context.setLineDash([7, 7]);
    context.lineDashOffset = index * 7;
    context.beginPath();
    context.moveTo(0, y(threshold));
    context.lineTo(width, y(threshold));
    context.stroke();
  }
  context.lineDashOffset = 0;

  for (const { key, css } of series) {
    const color = colors.getPropertyValue(css);
    context.strokeStyle = color;
    context.fillStyle = color;
    context.lineWidth = 2;
    context.lineJoin = 'round';
    context.lineCap = 'round';
    context.setLineDash(key === 'temperature' ? [3, 3] : []);
    context.beginPath();
    let previous = null;
    for (const sample of samples) {
      if (sample[key] === null) {
        previous = null;
        continue;
      }
      if (previous && sample.time - previous.time <= STALE_MS) {
        context.lineTo(x(sample.time), y(sample[key]));
      } else {
        context.moveTo(x(sample.time), y(sample[key]));
      }
      previous = sample;
    }
    context.stroke();

    for (const [index, sample] of samples.entries()) {
      if (sample[key] === null) continue;
      const next = samples[index + 1];
      const previous = samples[index - 1];
      const hasBefore = previous?.[key] != null && sample.time - previous.time <= STALE_MS;
      const hasAfter = next?.[key] != null && next.time - sample.time <= STALE_MS;
      if (hasAfter || (hasBefore && next)) continue;
      context.beginPath();
      context.arc(x(sample.time), y(sample[key]), 3, 0, Math.PI * 2);
      context.fill();
    }
  }
}

export function TrendChart({ history, lightThreshold, temperatureThreshold }) {
  const [range, setRange] = useState(60);
  const [showSamples, setShowSamples] = useState(false);
  const [scaleMode, setScaleMode] = useState('auto');
  const [customScale, setCustomScale] = useState(null);
  const [draftScale, setDraftScale] = useState(null);
  const [scaleError, setScaleError] = useState('');
  const canvas = useRef(null);
  const end = history.at(-1)?.time ?? 0;
  const span = range ? range * 1000 : Math.max(30_000, end - (history[0]?.time ?? end));
  const samples = useMemo(() => history.filter(({ time }) => time >= end - span), [history, end, span]);
  const readings = useMemo(
    () => samples.flatMap(({ light, temperature }) => [light, temperature]).filter((value) => value !== null),
    [samples],
  );
  const scale = useMemo(() => {
    const bounds = scaleMode === 'custom' ? customScale
      : scaleMode === 'fit' && readings.length > 0 ? fitReadings(readings) : null;
    return bounds ? { ...bounds, ticks: rangeTicks(bounds) }
      : automaticScale(readings, lightThreshold, temperatureThreshold);
  }, [scaleMode, customScale, readings, lightThreshold, temperatureThreshold]);
  const { min, max, ticks } = scale;

  function changeScaleMode(mode) {
    if (mode === 'custom' && !customScale) {
      setCustomScale({ min, max });
      setDraftScale({ min: String(min), max: String(max) });
    }
    setScaleError('');
    setScaleMode(mode);
  }

  function changeScaleBound(bound, value) {
    setDraftScale((current) => ({ ...current, [bound]: value }));
    setScaleError('');
  }

  function applyCustomScale(event) {
    event.preventDefault();
    const minimum = Number(draftScale.min);
    const maximum = Number(draftScale.max);
    if (!draftScale.min || !draftScale.max || !Number.isInteger(minimum) || !Number.isInteger(maximum)
        || minimum < 0 || maximum > MAX_COUNT || minimum >= maximum) {
      setScaleError(`Enter two whole counts from 0 to ${MAX_COUNT}. The minimum must be below the maximum.`);
      return;
    }
    setCustomScale({ min: minimum, max: maximum });
    setScaleError('');
  }

  useEffect(() => {
    const element = canvas.current;
    const redraw = () => paint(element, samples, end, span, scale, {
      light: lightThreshold, temperature: temperatureThreshold,
    });
    const observer = new ResizeObserver(redraw);
    const appearance = matchMedia('(prefers-color-scheme: light)');
    observer.observe(element);
    appearance.addEventListener('change', redraw);
    redraw();
    return () => {
      observer.disconnect();
      appearance.removeEventListener('change', redraw);
    };
  }, [samples, end, span, scale, lightThreshold, temperatureThreshold]);

  const hasReadings = readings.length > 0;
  const hasClippedReadings = readings.some((value) => isOutside(value, scale));
  const duration = Math.round(span / 1000);
  const thresholds = { light: lightThreshold, temperature: temperatureThreshold };

  return (
    <section id="history" className="panel min-w-0" aria-labelledby="history-title">
      <div className="flex flex-wrap items-center justify-between gap-4 px-5 pt-5 sm:px-6 sm:pt-6">
        <div>
          <h2 id="history-title" className="section-title">Sensor history</h2>
          <p className="mt-1 text-sm text-secondary">Filtered readings in ADC counts</p>
        </div>
        <div className="flex flex-wrap items-center gap-3">
          <div className="flex flex-wrap items-center gap-2 text-sm text-secondary">
            <label htmlFor="count-scale">Count scale</label>
            <select id="count-scale" className="scale-input" value={scaleMode}
              onChange={(event) => changeScaleMode(event.target.value)}>
              <option value="auto">Auto</option>
              <option value="fit">Fit readings</option>
              <option value="custom">Custom</option>
            </select>
          </div>
          <div className="segments" role="group" aria-label="History time range">
            {ranges.map(({ label, seconds }) => (
              <button key={label} type="button" aria-pressed={range === seconds} onClick={() => setRange(seconds)}>
                {label}
              </button>
            ))}
          </div>
        </div>
      </div>

      {scaleMode === 'custom' && (
        <form className="mx-5 mt-4 rounded-xl border border-line p-3 sm:mx-6" onSubmit={applyCustomScale} noValidate>
          <div className="flex flex-wrap items-end gap-3">
            <label className="grid gap-1 text-sm text-secondary">
              Minimum count
              <input className="scale-input w-28 font-mono" type="number" min="0" max={MAX_COUNT} step="1"
                required value={draftScale.min} onChange={(event) => changeScaleBound('min', event.target.value)}
                aria-invalid={Boolean(scaleError)} aria-describedby={scaleError ? 'count-scale-error' : undefined} />
            </label>
            <label className="grid gap-1 text-sm text-secondary">
              Maximum count
              <input className="scale-input w-28 font-mono" type="number" min="0" max={MAX_COUNT} step="1"
                required value={draftScale.max} onChange={(event) => changeScaleBound('max', event.target.value)}
                aria-invalid={Boolean(scaleError)} aria-describedby={scaleError ? 'count-scale-error' : undefined} />
            </label>
            <button className="control-button" type="submit">Apply scale</button>
          </div>
          {scaleError && <p id="count-scale-error" className="mt-2 text-sm text-alarm" role="alert">{scaleError}</p>}
        </form>
      )}

      <figure className="px-5 pt-5 sm:px-6">
        <figcaption className="sr-only">
          Light and temperature input across the last {duration} seconds of samples.
          The vertical axis spans {min} to {max} counts. Individual readings are available below.
        </figcaption>
        <div className="plot-layout" aria-hidden="true">
          <div className="axis-y">
            {ticks.map((tick) => <span key={tick} style={{ top: `${100 - (tick - min) * 100 / (max - min)}%` }}>{tick}</span>)}
          </div>
          <div className="plot-area">
            <canvas ref={canvas} />
            {!hasReadings && (
              <div className="plot-empty"><Activity aria-hidden="true" /> Waiting for readings</div>
            )}
          </div>
          <div className="axis-x">
            <span>−{duration}s</span>
            <span>−{Math.round(duration / 2)}s</span>
            <span>Latest</span>
          </div>
        </div>
        <ul className="mt-4 flex flex-wrap items-center gap-x-5 gap-y-2 text-sm text-secondary">
          {series.map(({ key, label, style }) => (
            <li key={key} className="flex items-center gap-2"><i className={style} aria-hidden="true" />{label}</li>
          ))}
          {series.map(({ key, label }) => thresholds[key] !== null && (
            <li key={key} className="flex items-center gap-2">
              <i className={`trace-limit ${key}`} aria-hidden="true" />
              <span>
                {label} limit · {thresholds[key]} counts
                {isOutside(thresholds[key], scale) && ' (outside scale)'}
              </span>
            </li>
          ))}
        </ul>
        {hasClippedReadings && <p className="mt-2 text-sm text-secondary">Some readings are outside this scale</p>}
      </figure>

      <div className="mt-5 border-t border-line px-5 sm:px-6">
        <button type="button" className="samples-button" aria-expanded={showSamples}
          aria-controls="sample-table" onClick={() => setShowSamples(!showSamples)}>
          <ChevronDown size={16} aria-hidden="true" className={showSamples ? 'rotate-180' : ''} />
          {showSamples ? 'Hide sample data' : 'View sample data'}
        </button>
        <div id="sample-table" hidden={!showSamples} className="sample-table mb-4">
          {showSamples && (samples.length === 0 ? <p className="text-sm text-secondary">No samples in this session</p> : (
            <table>
              <caption className="sr-only">Sample readings in ADC counts, newest first</caption>
              <thead><tr><th scope="col">Time</th><th scope="col">Sequence</th><th scope="col">Light</th><th scope="col">Temp. input</th></tr></thead>
              <tbody>
                {samples.toReversed().map((sample) => (
                  <tr key={sample.time}>
                    <td>{sampleTime.format(sample.time)}</td>
                    <td>{sample.sequence ?? '—'}</td>
                    <td>{sample.light ?? '—'}</td>
                    <td>{sample.temperature ?? '—'}</td>
                  </tr>
                ))}
              </tbody>
            </table>
          ))}
        </div>
      </div>
    </section>
  );
}
