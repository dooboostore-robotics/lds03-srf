// <lds03-srf-panel>: what the lidar says about itself and its latest scan seen from above, as Lds03Plugin hands them over
import { elementDefine, onConnectedAfter, onConnectedBody, query } from '@dooboostore/simple-web-component';
import { t } from 'srf-viz/i18n';
import { setLevel } from 'srf-viz/util';

export type Scan = SrfViz.Messages[4];
export type Status = SrfViz.Messages[10]['status'][number];

export const USED = 'rgb(255, 85, 85)', OWN = 'rgb(255, 210, 60)';  // red as in Qt Viz and RViz; yellow: seen, but not used

/** The beams that the scan filter left out (the robot itself): null in all other places. `raw` is scan_raw, the scan as it was measured */
export function ownRanges(scan: Scan, raw: Scan | undefined): (number | null)[] {
  if (!raw || raw.ranges.length !== scan.ranges.length || Math.abs(raw.header.stamp - scan.header.stamp) > 0.5) return [];
  return raw.ranges.map((range, i) => (Number.isNaN(scan.ranges[i]) && Number.isFinite(range) ? range : null));
}

export interface Lds03 extends HTMLElement {
  /** the name of the status, to say that it does not come */
  about: string;
  /** null: nothing came for a while */
  show(status: Status | null): void;
  /** null: an empty plot. raw: the same scan with the robot itself in it, when there is a filter */
  plot(scan: Scan | null, raw?: Scan): void;
}

const LEVELS = ['ok', 'warn', 'bad'];

// Seen from above: robot forward is up, rings every metre.
function drawScan(canvas: HTMLCanvasElement, scan: Scan | null, own: (number | null)[]) {
  const context = canvas.getContext('2d')!;
  const size = canvas.width;
  context.clearRect(0, 0, size, size);
  if (!scan) return;
  const center = size / 2;
  const range = Math.min(scan.range_max > 0 ? scan.range_max : 4, 4);
  const scale = (center - 4) / range;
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
  for (const [ranges, color] of [[own, OWN], [scan.ranges || [], USED]] as const) {
    context.fillStyle = color;
    for (let i = 0; i < ranges.length; i += 1) {
      const r = ranges[i];
      if (r === null || !Number.isFinite(r) || r < scan.range_min || r > range) continue;
      const angle = scan.angle_min + i * scan.angle_increment;
      context.fillRect(center - r * Math.sin(angle) * scale - 1, center - r * Math.cos(angle) * scale - 1, 2, 2);
    }
  }
}

export default (w: Window) => {
  const tagName = 'lds03-srf-panel';
  if (w.customElements.get(tagName)) return tagName;

  @elementDefine(tagName, { window: w })
  class Lds03Impl extends w.HTMLElement implements Lds03 {
    about = '';
    private status: Status | null = null;
    private scan: Scan | null = null;
    private raw: Scan | undefined;
    @query('canvas') private canvas!: HTMLCanvasElement | null;

    @onConnectedBody
    render() {
      const row = (name: string, label: SrfViz.Said) => `<div class="field"><label>${label}</label><div class="value" data-value="${name}"></div></div>`;
      return `
        <style>
          lds03-srf-panel { display: contents; }
          lds03-srf-panel :is([data-value=scans], [data-value=bad], [data-value=age]) { font-weight: 600; }
          lds03-srf-panel [data-value=used]::before { content: '● '; color: ${USED}; }
          lds03-srf-panel [data-value=own]::before { content: '● '; color: ${OWN}; }
          lds03-srf-panel canvas { width: 100%; max-width: 220px; aspect-ratio: 1; justify-self: center; background: #11161d; border-radius: 4px; }
        </style>
        ${row('status', t('lds03-srf.lds03.status'))}
        ${row('scans', t('lds03-srf.common.scans'))}
        ${row('bad', t('lds03-srf.common.bad_packets'))}
        ${row('age', t('lds03-srf.common.scan_age'))}
        ${row('port', t('lds03-srf.common.port'))}
        ${row('used', t('lds03-srf.lds03.used'))}
        ${row('own', t('lds03-srf.lds03.own'))}
        <canvas width="220" height="220"></canvas>
      `;
    }

    show(status: Status | null) {
      this.status = status;
      if (this.canvas) this.draw();
    }

    /** also when it was shown before there was a body */
    @onConnectedAfter
    draw() {
      const write = (name: string, text: SrfViz.Said, level = '') => setLevel(this.querySelector<HTMLElement>(`[data-value=${name}]`)!, text, level);
      const { status } = this;
      if (!status) {
        write('status', t('lds03-srf.lds03.no_data_2', this.about));
        for (const name of ['scans', 'bad', 'age', 'port']) write(name, '-');
        return;
      }
      const values = new Map((status.values || []).map((entry) => [entry.key, entry.value]));
      const get = (key: string) => values.get(key) ?? '-';
      write('status', status.message || '-', LEVELS[Math.min(status.level, 2)]);
      write('scans', get('scans'));
      write('bad', get('bad_packets'), get('bad_packets') === '0' ? 'ok' : 'warn');
      write('age', `${get('scan_age')} s`, Number(get('scan_age')) > 2 ? 'warn' : '');
      write('port', t('lds03-srf.common.connected', get('port'), get('connected')));
    }

    plot(scan: Scan | null, raw?: Scan) {
      this.scan = scan;
      this.raw = raw;
      this.drawPlot();
    }

    @onConnectedAfter
    drawPlot() {
      const { canvas, scan } = this;
      if (!canvas) return;
      const own = scan ? ownRanges(scan, this.raw) : [], used = scan?.ranges.filter((r) => Number.isFinite(r) && r >= scan.range_min && r <= scan.range_max);
      drawScan(canvas, scan, own);
      this.querySelector('[data-value=used]')!.textContent = used ? String(used.length) : '-';
      this.querySelector('[data-value=own]')!.textContent = scan ? String(own.filter((r) => r !== null).length) : '-';
    }
  }

  return tagName;
};
