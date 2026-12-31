import { t } from 'srf-viz/i18n';
import type { Scan } from './Lds03.ts';

type ScanHost = { latest(name: 'scan'): Scan | undefined } & SrfViz.Host;

const COLOR = 'rgba(255, 85, 85, 0.9)';  // Qt Viz/RViz와 같은 빨강

/** 지도 위 레이저 점 (key scan, 위쪽 Scan 버튼): scan 토픽을 그 frame 의 TF 로 놓는다 */
export class ScanDrawing {
  readonly overlays: SrfViz.Overlay[] = [
    { key: 'scan', topics: ['scan'], label: t('lds03-srf.lds03.laser_scan'), color: 'rgb(255, 85, 85)', tool: t('lds03-srf.lds03.scan') },
    {
      order: 40, order3d: 34,
      draw2d: (context, { worldToScreen }) => {
        context.fillStyle = COLOR;
        this.eachPoint((x, y) => {
          const point = worldToScreen(x, y);
          context.fillRect(point.x - 1, point.y - 1, 2, 2);
        });
      },
      draw3d: (context, { project3d }) => {
        context.fillStyle = COLOR;
        this.eachPoint((x, y) => {
          const point = project3d(x, y, 0.05);
          if (!point) return;
          const size = Math.max(1, Math.min(3, 90 / point.depth));
          context.fillRect(point.x - size * 0.5, point.y - size * 0.5, size, size);
        });
      },
    },
  ];

  constructor(private readonly host: ScanHost) {}

  /** 바닥 위의 자리마다. 껐거나 놓을 곳을 모르면 없다 */
  private eachPoint(draw: (x: number, y: number) => void) {
    const scan = this.host.settings.scan ? this.host.latest('scan') : undefined, at = scan && this.host.frameTransform(scan.header.frame);
    if (!scan || !at) return;
    const { ranges, range_min, range_max, angle_min, angle_increment } = scan, stride = ranges.length > 720 ? 2 : 1;
    for (let index = 0; index < ranges.length; index += stride) {
      const range = ranges[index], angle = at.yaw + angle_min + index * angle_increment;
      if (Number.isFinite(range) && range >= range_min && range <= range_max) draw(at.x + Math.cos(angle) * range, at.y + Math.sin(angle) * range);
    }
  }
}
