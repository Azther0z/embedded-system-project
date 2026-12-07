import { netpieConfigured, readShadow } from '../../../netpie.js';

export async function GET() {
  const headers = { 'Cache-Control': 'no-store' };
  if (!netpieConfigured()) {
    return Response.json({ error: 'NETPIE credentials are missing' }, { status: 503, headers });
  }
  try {
    return Response.json({ data: await readShadow() }, { headers });
  } catch {
    return Response.json({ error: 'Could not read NETPIE Shadow' }, { status: 502, headers });
  }
}
