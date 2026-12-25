import { tr } from '../i18n.js';
import { element, row, setLevel } from './util.js';

// LDS-03 panel (lds03_srf): the lidar's diagnostics status from Lds03Node — level, message, scans, bad packets,
// scan age — and a small polar plot of the latest scan. Reads only topics. Status name: ?status=<name> on the module URL.
const NAME = new URL(import.meta.url).searchParams.get('status') || 'LDS-03';
const LEVELS = ['ok', 'warn', 'bad'];

// 지도 위 레이저 점 (key scan, 위쪽 Scan 버튼): scan 토픽을 그 frame 의 TF 로 놓는다
// ---- srf-viz 코어 app.js 에서 옮긴 그리기 함수가 그대로 돌게, 코어의 전역 이름을 host 로 잇는다 ----
let host = null;
let state = null;  // settings · latest · tf — 코어 state 와 같은 모양
let context = null, context3d = null, worldToScreen = null, project3d = null;
const topic = (name) => host.latest(name);
const frameTransform = (...args) => host.frameTransform(...args);
function bindHost(viewerHost) {
  host = viewerHost;
  state = { settings: host.settings, latest: { get: host.latest }, tf: { keys: () => host.tfFrames().values() } };
}
const in2d = (draw) => (ctx, info) => {
  context = ctx;
  worldToScreen = info.worldToScreen;
  draw();
};
const in3d = (draw) => (ctx, info) => {
  context3d = ctx;
  project3d = info.project3d;
  draw();
};

function drawScan() {
  if (!state.settings.scan) return;
  const scan = topic('scan');
  if (!scan) return;
  const transform = frameTransform(scan.header.frame);
  if (!transform) return;
  context.fillStyle = 'rgba(255, 85, 85, 0.9)';  // Qt Viz/RViz와 같은 빨강
  const count = scan.ranges.length;
  const stride = count > 720 ? 2 : 1;
  const cosYaw = Math.cos(transform.yaw);
  const sinYaw = Math.sin(transform.yaw);
  for (let index = 0; index < count; index += stride) {
    const range = scan.ranges[index];
    if (!Number.isFinite(range) || range < scan.range_min || range > scan.range_max) continue;
    const angle = scan.angle_min + index * scan.angle_increment;
    const localX = Math.cos(angle) * range;
    const localY = Math.sin(angle) * range;
    const x = transform.x + cosYaw * localX - sinYaw * localY;
    const y = transform.y + sinYaw * localX + cosYaw * localY;
    const screen = worldToScreen(x, y);
    context.fillRect(screen.x - 1, screen.y - 1, 2, 2);
  }
}

function draw3dScan() {
  if (!state.settings.scan) return;
  const scan = topic('scan');
  if (!scan) return;
  const transform = frameTransform(scan.header.frame);
  if (!transform) return;
  context3d.fillStyle = 'rgba(255, 85, 85, 0.9)';  // Qt Viz/RViz와 같은 빨강
  const count = scan.ranges.length;
  const stride = count > 720 ? 2 : 1;
  const cy = Math.cos(transform.yaw);
  const sy = Math.sin(transform.yaw);
  for (let index = 0; index < count; index += stride) {
    const range = scan.ranges[index];
    if (!Number.isFinite(range) || range < scan.range_min || range > scan.range_max) continue;
    const angle = scan.angle_min + index * scan.angle_increment;
    const localX = Math.cos(angle) * range;
    const localY = Math.sin(angle) * range;
    const worldX = transform.x + cy * localX - sy * localY;
    const worldY = transform.y + sy * localX + cy * localY;
    const point = project3d(worldX, worldY, 0.05);
    if (point) {
      const size = Math.max(1, Math.min(3, 90 / point.depth));
      context3d.fillRect(point.x - size * 0.5, point.y - size * 0.5, size, size);
    }
  }
}

function addScanDisplay(viewerHost) {
  bindHost(viewerHost);
  host.addOverlay({ key: 'scan', topics: ['scan'], label: tr('lds03-srf.lds03.laser_scan'), color: 'rgb(255, 85, 85)', tool: tr('lds03-srf.lds03.scan') });
  host.addOverlay({ order: 40, order3d: 34, draw2d: in2d(drawScan), draw3d: in3d(draw3dScan) });
}

export function init(host) {
  addScanDisplay(host);
  const body = host.addPanel('LDS-03');
  const status = row(body, tr('lds03-srf.lds03.status'));
  const scans = row(body, tr('lds03-srf.common.scans'));
  const bad = row(body, tr('lds03-srf.common.bad_packets'));
  const age = row(body, tr('lds03-srf.common.scan_age'));
  const port = row(body, tr('lds03-srf.common.port'));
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
      setLevel(status, tr('lds03-srf.lds03.no_data_2', NAME));
      for (const node of [scans, bad, age, port]) setLevel(node, '-');
      return;
    }
    const values = new Map((latest.values || []).map((entry) => [entry.key, entry.value]));
    const get = (key) => values.get(key) ?? '-';
    setLevel(status, latest.message || '-', LEVELS[Math.min(latest.level, 2)]);
    setLevel(scans, get('scans'));
    setLevel(bad, get('bad_packets'), get('bad_packets') === '0' ? 'ok' : 'warn');
    setLevel(age, `${get('scan_age')} s`, Number(get('scan_age')) > 2 ? 'warn' : '');
    setLevel(port, tr('lds03-srf.common.connected', get('port'), get('connected')));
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
  // 로봇 여럿: 보는 로봇의 것을 보인다 — 바꾸면 앞 로봇의 값 · 그림을 지운다
  window.addEventListener('app-reference', () => { latest = null; show(); canvas.getContext('2d').clearRect(0, 0, canvas.width, canvas.height); });
  setInterval(show, 1000);
  show();
}
