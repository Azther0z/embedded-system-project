'use client';

import { useState } from 'react';
import {
  Activity, ArrowRight, ArrowUpRight, AudioLines, Cloud, Cpu, Radio, Sun, Thermometer, TriangleAlert,
} from 'lucide-react';
import { TrendChart } from './TrendChart.jsx';
import { useTelemetry } from './telemetry.js';
import { STALE_MS } from './shadow.js';
import { DeviceControls } from './DeviceControls.jsx';

function ModeSwitch({ mode, setMode }) {
  return (
    <div className="segments source-switch" role="group" aria-label="Data source">
      <button type="button" aria-pressed={mode === 'demo'} onClick={() => setMode('demo')}>
        <Activity size={16} aria-hidden="true" /> Demo
      </button>
      <button type="button" aria-pressed={mode === 'live'} onClick={() => setMode('live')}>
        <Radio size={16} aria-hidden="true" /> Live
      </button>
    </div>
  );
}

function SensorCard({ name, value, note, icon: Icon, tone, pin, alarm }) {
  return (
    <article className="panel min-w-0 px-5 py-5 sm:px-6" aria-label={name}>
      <div className="flex items-center gap-3">
        <span className={`sensor-icon ${tone}`}><Icon size={18} strokeWidth={1.5} aria-hidden="true" /></span>
        <h2 className="text-base font-medium">{name}</h2>
        {pin && <span className="pin ml-auto">{pin}</span>}
      </div>
      <div className="mt-4 flex flex-wrap items-baseline gap-x-2">
        <span className={`metric ${tone}`}>{value}</span>
        {pin && <span className="text-sm text-secondary">counts</span>}
        {alarm === true && <span className="text-sm font-medium text-alarm">Triggered</span>}
      </div>
      <p className="mt-1 text-sm text-secondary">{note}</p>
    </article>
  );
}

function streamStatus(mode, configured, sample, age, error) {
  if (mode === 'live' && !configured) return ['Setup needed', 'idle'];
  if (!sample) return error ? ['Connection error', 'alert'] : ['Waiting for sample', 'idle'];
  if (age < 0) return ['Clock mismatch', 'alert'];
  if (age > STALE_MS) return ['Stale sample', 'alert'];
  if (error) return ['Connection interrupted', 'alert'];
  return ['Current sample', 'current'];
}

function SampleStatus({ mode, configured, sample, age, error, size, status, tone }) {
  const source = mode === 'demo' ? 'Local simulator' : 'NETPIE Shadow';
  return (
    <section className="panel flex flex-col px-5 pt-5 sm:px-6 sm:pt-6" aria-labelledby="sample-title">
      <h2 id="sample-title" className="section-title">Sample status</h2>
      <div className={`status-indicator mt-5 ${tone}`} role="status">
        <span aria-hidden="true" />{status}
      </div>
      <dl className="status-list mt-3">
        <div><dt>Source</dt><dd>{source}</dd></div>
        <div><dt>Sample age</dt><dd>{age === null || age < 0 ? '—' : `${Math.floor(age / 1000)} s`}</dd></div>
        <div><dt>Sequence</dt><dd>{sample?.sequence ?? '—'}</dd></div>
        <div><dt>Session samples</dt><dd>{size} / 90</dd></div>
      </dl>
      <div className="mt-auto pt-5">
        <div className="status-note border-t border-line py-4">
          {mode === 'live' && !configured ? (
            <p>Set the NETPIE Client ID and Token in the dashboard’s local environment to watch the device</p>
          ) : error ? (
            <p>NETPIE could not be reached. Retrying automatically</p>
          ) : age < 0 ? (
            <p>The sample timestamp is ahead of this browser’s clock</p>
          ) : (
            <p>Samples go stale after 10 seconds. History resets when you reload or switch sources</p>
          )}
        </div>
      </div>
    </section>
  );
}

function SignalPath() {
  return (
    <div className="flex flex-wrap items-center gap-x-4 gap-y-2 text-sm text-secondary">
      <span className="inline-flex items-center gap-2"><Cpu size={16} aria-hidden="true" /> STM32</span>
      <ArrowRight size={14} aria-hidden="true" />
      <span className="inline-flex items-center gap-2"><Radio size={16} aria-hidden="true" /> ESP32</span>
      <ArrowRight size={14} aria-hidden="true" />
      <span className="inline-flex items-center gap-2"><Cloud size={16} aria-hidden="true" /> NETPIE</span>
    </div>
  );
}

function Monitor({ mode, configured, initialNow }) {
  const { sample, history, now, age, error } = useTelemetry(mode, configured, initialNow);
  const [status, statusTone] = streamStatus(mode, configured, sample, age, error);
  const isOld = age !== null && (age > STALE_MS || age < 0);
  const alarm = sample?.alarm;
  const alarmValue = alarm == null ? '—' : alarm ? 'On' : 'Off';
  const alarmNote = isOld ? 'Last reported state' : sample?.lightThreshold && sample?.temperatureThreshold
    ? `Light ≥ ${sample.lightThreshold} or temp. ≥ ${sample.temperatureThreshold} counts`
    : 'Reported by device';

  return (
    <>
      {mode === 'live' && (statusTone === 'alert' || sample?.simulated) && (
        <p className="mb-4 flex items-center gap-2 text-sm text-secondary">
          {statusTone === 'alert' && <TriangleAlert size={16} aria-hidden="true" className="text-alarm" />}
          {sample?.simulated && 'Device is sending simulated data'}
          {sample?.simulated && statusTone === 'alert' && ' · '}
          {statusTone === 'alert' && status}
        </p>
      )}
      <section className="grid gap-4 sm:grid-cols-3" aria-label="Latest device readings">
        <SensorCard name="Light" value={sample?.light ?? '—'} pin="A0" icon={Sun} tone="light"
          note={sample?.lightFault ? 'Input fault' : '10-period EMA'} />
        <SensorCard name="Temperature input" value={sample?.temperature ?? '—'} pin="A1" icon={Thermometer} tone="temperature"
          note={sample?.temperatureFault ? 'Input fault' : sample && !sample.rawMode ? 'Raw input unavailable' : '10-period EMA'} />
        <SensorCard name="Buzzer alarm" value={alarmValue} alarm={alarm} icon={AudioLines}
          tone={alarm ? 'alarm' : 'neutral'} note={alarmNote} />
      </section>

      <div className="mt-4 grid items-start gap-4 lg:grid-cols-[minmax(0,2.55fr)_minmax(16rem,1fr)]">
        <div className="min-w-0 lg:col-start-1 lg:row-start-1">
          <TrendChart history={history} lightThreshold={sample?.lightThreshold ?? null}
            temperatureThreshold={sample?.temperatureThreshold ?? null} />
        </div>
        <div className="grid min-w-0 gap-4 lg:col-start-2 lg:row-start-1">
          <SampleStatus mode={mode} configured={configured} sample={sample} age={age} error={error}
            size={history.length} status={status} tone={statusTone} />
        </div>
      </div>

      <div className="mt-4">
        <DeviceControls mode={mode} configured={configured} sample={sample} now={now} online={!error} />
      </div>

      <footer className="mt-6 flex flex-wrap items-center justify-between gap-x-5 gap-y-3 border-t border-line py-4">
        <SignalPath />
        <p className="max-w-lg text-sm text-muted">
          Uncalibrated ADC counts · EMA α = 2/11 · Disconnected inputs can show noise
        </p>
      </footer>
    </>
  );
}

export default function Dashboard({ configured, initialNow }) {
  const [{ mode, startedAt }, setSource] = useState({
    mode: configured ? 'live' : 'demo',
    startedAt: initialNow,
  });

  function setMode(next) {
    if (next !== mode) setSource({ mode: next, startedAt: Date.now() });
  }

  return (
    <>
      <header className="masthead">
        <div className="shell flex min-h-16 items-center justify-between gap-4">
          <div className="flex items-center gap-3">
            <span className="brand-mark"><Activity size={20} strokeWidth={1.6} aria-hidden="true" /></span>
            <span className="font-medium">Room Guard</span>
          </div>
          <a className="portal-link" href="https://portal.netpie.io/p/P636805670405/dash/DH516639617241"
            target="_blank" rel="noreferrer">NETPIE portal <ArrowUpRight size={16} aria-hidden="true" /></a>
        </div>
      </header>

      <main className="shell pt-8 sm:pt-10">
        <div className="mb-6 flex flex-wrap items-end justify-between gap-5 sm:mb-8">
          <div>
            <h1 className="page-title">Sensor monitor</h1>
            <p className="mt-2 text-secondary">
              {mode === 'demo' ? 'Simulated Room Guard readings' : 'Room Guard device readings from NETPIE'}
            </p>
          </div>
          <div className="flex flex-wrap items-center gap-x-4 gap-y-2">
            <a className="portal-link" href="#controls">Device controls</a>
            <ModeSwitch mode={mode} setMode={setMode} />
          </div>
        </div>
        <Monitor key={mode} mode={mode} configured={configured} initialNow={startedAt} />
      </main>
    </>
  );
}
