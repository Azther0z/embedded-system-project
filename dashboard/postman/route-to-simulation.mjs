// Load only when running the dashboard against the local Postman simulation.
const fetchFromNetwork = globalThis.fetch;
const shadow = 'https://api.netpie.io/v2/device/shadow/data';

globalThis.fetch = function fetchFromSimulation(input, options) {
  if (String(input) !== shadow) return fetchFromNetwork(input, options);
  if (process.env.NETPIE_CLIENT_ID !== 'fixture' || process.env.NETPIE_TOKEN !== 'fixture') {
    throw new Error('The NETPIE simulation only accepts fixture credentials');
  }
  return fetchFromNetwork('http://127.0.0.1:4181/netpie/v2/device/shadow/data', options);
};
