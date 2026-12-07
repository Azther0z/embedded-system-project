import '@fontsource-variable/ibm-plex-sans/wght.css';
import '@fontsource/ibm-plex-mono/400.css';
import '@fontsource/ibm-plex-mono/500.css';
import '../styles.css';

export const metadata = {
  title: 'Room Guard · Sensor monitor',
  description: 'Room Guard sensor telemetry and device controls',
};

export default function RootLayout({ children }) {
  return <html lang="en"><body>{children}</body></html>;
}
