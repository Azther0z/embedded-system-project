import { connection } from 'next/server';
import Dashboard from '../Dashboard.jsx';
import { netpieConfigured } from '../netpie.js';

export default async function Page() {
  await connection();
  return <Dashboard configured={netpieConfigured()} initialNow={Date.now()} />;
}
