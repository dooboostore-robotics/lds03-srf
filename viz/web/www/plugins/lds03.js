import { element, row, setLevel } from './util.js';

// LDS-03 panel (lds03_srf): the lidar's diagnostics status from Lds03Node — level, message, scans, bad packets,
// scan age — and a small polar plot of the latest scan. Reads only topics. Status name: ?status=<name> on the module URL.
const NAME = new URL(import.meta.url).searchParams.get('status') || 'LDS-03';
const LEVELS = ['ok', 'warn', 'bad'];

export function init(host) {
  const body = host.addPanel('LDS-03');
  const status = row(body, 'status');
  const scans = row(body, 'scans');
  const bad = row(body, 'bad packets');
  const age = row(body, 'scan age');
  const port = row(body, 'port');
  for (const node of [scans, bad, age]) node.style.fontWeight = '600';
  const canvas = element('canvas');
  canvas.width = 220;
  canvas.height = 220;
  canvas.style.cssText = 'width: 100%; max-width: 220px; aspect-ratio: 1; justify-self: center; background: #11161d; border-radius: 4px;';
  body.append(canvas);

  let latest = null;
  let at = 0;
  const show = () => {
    if (!latest || performance.now() - at > 3000) {
      setLevel(status, `no data (${NAME})`);
      for (const node of [scans, bad, age, port]) setLevel(node, '-');
      return;
    }
    const values = new Map((latest.values || []).map((entry) => [entry.key, entry.value]));
    const get = (key) => values.get(key) ?? '-';
    setLevel(status, latest.message || '-', LEVELS[Math.min(latest.level, 2)]);
    setLevel(scans, get('scans'));
    setLevel(bad, get('bad_packets'), get('bad_packets') === '0' ? 'ok' : 'warn');
    setLevel(age, `${get('scan_age')} s`, Number(get('scan_age')) > 2 ? 'warn' : '');
    setLevel(port, `${get('port')} · connected ${get('connected')}`);
  };

  // Seen from above: robot forward is up, rings every metre.
  const draw = (scan) => {
    const context = canvas.getContext('2d');
    const size = canvas.width;
    const center = size / 2;
    const range = Math.min(scan.range_max > 0 ? scan.range_max : 4, 4);
    const scale = (center - 4) / range;
    context.clearRect(0, 0, size, size);
    context.strokeStyle = '#2a3340';
    for (let metre = 1; metre <= range; metre += 1) {
      context.beginPath();
      context.arc(center, center, metre * scale, 0, Math.PI * 2);
      context.stroke();
    }
    context.beginPath();
    context.moveTo(center, center);
    context.lineTo(center, 4);
    context.stroke();
    context.fillStyle = 'rgb(255, 85, 85)';
    const ranges = scan.ranges || [];
    for (let i = 0; i < ranges.length; i += 1) {
      const r = ranges[i];
      if (!Number.isFinite(r) || r < scan.range_min || r > range) continue;
      const angle = scan.angle_min + i * scan.angle_increment;
      context.fillRect(center - r * Math.sin(angle) * scale - 1, center - r * Math.cos(angle) * scale - 1, 2, 2);
    }
  };

  host.onTopic('diagnostics', (message) => {
    for (const item of (message.status || [])) {
      if (item.name !== NAME) continue;
      latest = item;
      at = performance.now();
    }
    show();
  });
  host.onTopic('scan', draw);
  setInterval(show, 1000);
  show();
}
