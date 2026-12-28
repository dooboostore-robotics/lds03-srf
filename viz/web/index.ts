import { t } from 'srf-viz/i18n';
import defineLds03, { type Lds03, type Scan, type Status } from './Lds03.ts';

// LDS-03 panel (lds03_srf): the lidar's diagnostics status from Lds03Node — level, message, scans, bad packets,
// scan age — and a small polar plot of the latest scan (Lds03.ts), and the scan on the maps. Reads only topics. Status name: ?status=<name> on the module URL.
const NAME = new URL(import.meta.url).searchParams.get('status') || 'LDS-03';

type Diagnostics = SrfViz.Messages[10];
type Lds03Host = {
  onTopic(name: 'scan', callback: (scan: Scan) => void): () => void;
  onTopic(name: 'diagnostics', callback: (message: Diagnostics) => void): () => void;
  latest(name: 'scan'): Scan | undefined;
} & SrfViz.Host;

// 지도 위 레이저 점 (key scan, 위쪽 Scan 버튼): scan 토픽을 그 frame 의 TF 로 놓는다
let host: Lds03Host;
let context: CanvasRenderingContext2D, context3d: CanvasRenderingContext2D, worldToScreen: SrfViz.View2d['worldToScreen'], project3d: SrfViz.View3d['project3d'];  // 지금 그리는 화면의 것

function drawScan() {
  if (!host.settings.scan) return;
  const scan = host.latest('scan');
  if (!scan) return;
  const transform = host.frameTransform(scan.header.frame);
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
  if (!host.settings.scan) return;
  const scan = host.latest('scan');
  if (!scan) return;
  const transform = host.frameTransform(scan.header.frame);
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

function addScanDisplay() {
  host.addOverlay({ key: 'scan', topics: ['scan'], label: t('lds03-srf.lds03.laser_scan'), color: 'rgb(255, 85, 85)', tool: t('lds03-srf.lds03.scan') });
  host.addOverlay({ order: 40, order3d: 34,
    draw2d(ctx, info) { context = ctx; worldToScreen = info.worldToScreen; drawScan(); },
    draw3d(ctx, info) { context3d = ctx; project3d = info.project3d; draw3dScan(); } });
}

function lds03(viewerHost: Lds03Host) {
  host = viewerHost;
  addScanDisplay();
  const panel = document.createElement(defineLds03(window)) as Lds03;
  panel.about = NAME;
  host.addPanel('LDS-03').append(panel);

  let latest: Status | null = null;
  let at = 0;
  const show = () => panel.show(performance.now() - at > 3000 ? null : latest);

  host.onTopic('diagnostics', (message) => {
    for (const item of (message.status || [])) {
      if (item.name !== NAME) continue;
      latest = item;
      at = performance.now();
    }
    show();
  });
  host.onTopic('scan', (scan) => panel.plot(scan));
  // 로봇 여럿: 보는 로봇의 것을 보인다 — 바꾸면 앞 로봇의 값 · 그림을 지운다
  window.addEventListener('app-reference', () => { latest = null; show(); panel.plot(null); });
  setInterval(show, 1000);
  show();
}

export const plugins = { lds03 };
