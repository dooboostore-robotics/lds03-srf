import { t } from 'srf-viz/i18n';
import { OWN, ownRanges, USED, type Scan } from './Lds03.ts';

type ScanHost = { latest(name: 'scan' | 'scan_raw'): Scan | undefined } & SrfViz.Host;

/** 지도 위 레이저 점 (위쪽 Scan 버튼): scan 토픽을 그 frame 의 TF 로 놓는다. 거른 점 (제 몸) 은 로봇 위에 노랗게, 따로 켜고 끈다 */
export class ScanDrawing {
  readonly overlays: SrfViz.Overlay[] = [
    { key: 'scan', topics: ['scan'], label: t('lds03-srf.lds03.laser_scan'), color: USED, tool: t('lds03-srf.lds03.scan'), ...this.points(USED, 40, 34, (scan) => scan.ranges) },
    { key: 'scan_raw', topics: ['scan_raw'], label: t('lds03-srf.lds03.own_points'), color: OWN, tool: t('lds03-srf.lds03.own_points'), ...this.points(OWN, 85, 45, (scan) => ownRanges(scan, this.host.latest('scan_raw'))) },
  ];

  constructor(private readonly host: ScanHost) {}

  private points(color: string, order: number, order3d: number, rangesOf: (scan: Scan) => (number | null)[]): Pick<SrfViz.Overlay, 'order' | 'order3d' | 'draw2d' | 'draw3d'> {
    return {
      order, order3d,
      draw2d: (context, { worldToScreen }) => {
        context.fillStyle = color;
        this.eachPoint(rangesOf, (x, y) => {
          const point = worldToScreen(x, y);
          context.fillRect(point.x - 1, point.y - 1, 2, 2);
        });
      },
      draw3d: (context, { project3d }) => {
        context.fillStyle = color;
        this.eachPoint(rangesOf, (x, y) => {
          const point = project3d(x, y, 0.05);
          if (!point) return;
          const size = Math.max(1, Math.min(3, 90 / point.depth));
          context.fillRect(point.x - size * 0.5, point.y - size * 0.5, size, size);
        });
      },
    };
  }

  /** 바닥 위의 자리마다. 놓을 곳을 모르면 없다 */
  private eachPoint(rangesOf: (scan: Scan) => (number | null)[], draw: (x: number, y: number) => void) {
    const scan = this.host.latest('scan'), at = scan && this.host.frameTransform(scan.header.frame);
    if (!scan || !at) return;
    const { range_min, range_max, angle_min, angle_increment } = scan, ranges = rangesOf(scan), stride = ranges.length > 720 ? 2 : 1;
    for (let index = 0; index < ranges.length; index += stride) {
      const range = ranges[index], angle = at.yaw + angle_min + index * angle_increment;
      if (range !== null && Number.isFinite(range) && range >= range_min && range <= range_max) draw(at.x + Math.cos(angle) * range, at.y + Math.sin(angle) * range);
    }
  }
}
