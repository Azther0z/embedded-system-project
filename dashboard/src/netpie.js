const endpoint = 'https://api.netpie.io/v2/device/shadow/data';

export function netpieConfigured() {
  return Boolean(process.env.NETPIE_CLIENT_ID && process.env.NETPIE_TOKEN);
}

async function requestShadow(method, data) {
  const response = await fetch(endpoint, {
    method,
    headers: {
      Authorization: `Device ${process.env.NETPIE_CLIENT_ID}:${process.env.NETPIE_TOKEN}`,
      ...(data && { 'Content-Type': 'application/json' }),
    },
    body: data ? JSON.stringify({ data }) : undefined,
    cache: 'no-store',
    redirect: 'error',
    signal: AbortSignal.timeout(5000),
  });

  if (!response.ok) throw new Error('NETPIE request failed');
  if (method === 'PUT' && response.status === 204) return;
  const result = await response.json();
  const status = Number(result.status ?? response.status);
  if (status < 200 || status >= 300 || !Number.isFinite(status)) {
    throw new Error('NETPIE rejected the request');
  }
  return result.data;
}

export async function readShadow() {
  const data = await requestShadow('GET');
  if (!data || typeof data !== 'object' || Array.isArray(data)) {
    throw new Error('NETPIE returned an invalid Shadow');
  }
  return data;
}

export function writeShadow(field, command) {
  return requestShadow('PUT', { [field]: command });
}
