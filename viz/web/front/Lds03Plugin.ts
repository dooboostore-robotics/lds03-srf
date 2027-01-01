import { DeviceStatus } from 'srf-viz/device_status';
import defineLds03, { type Lds03, type Scan } from './Lds03.ts';
import { ScanDrawing } from './ScanDrawing.ts';

export type Lds03Host = {
  subscribe(name: 'scan' | 'scan_raw', callback: (scan: Scan) => void): () => void;
  subscribe(name: 'diagnostics', callback: (message: SrfViz.Messages[10]) => void): () => void;
  latest(name: 'scan' | 'scan_raw'): Scan | undefined;
} & SrfViz.Host;

/**
 * LDS-03 (lds03_srf): the panel with the lidar's diagnostics status from Lds03Node — level, message, scans, bad packets, scan age —
 * and a small polar plot of the latest scan, and the scan on the maps. What the scan filter left out (the robot itself) is yellow. Reads only topics
 */
export class Lds03Plugin implements SrfViz.PluginDefinition {
  private readonly status: DeviceStatus;
  private panel: Lds03 | null = null;  // while it is shown
  private timer = 0;
  readonly overlays: SrfViz.Overlay[];

  readonly menu: SrfViz.PluginMenu<Lds03> = {
    title: 'LDS-03',
    factory: ({ window }) => Object.assign(window.document.createElement(defineLds03(window)) as Lds03, { about: this.name }),
    connected: ({ window }, panel) => {
      this.panel = panel;
      panel.plot(this.host.latest('scan') ?? null, this.host.latest('scan_raw'));
      this.timer = window.setInterval(() => this.show(), 1000);
      this.show();
    },
    disconnected: ({ window }) => {
      window.clearInterval(this.timer);
      this.panel = null;
    },
  };

  constructor(private readonly host: Lds03Host, private readonly name: string) {
    this.overlays = new ScanDrawing(host).overlays;
    this.status = new DeviceStatus(host, name, () => this.show());
    host.subscribe('scan_raw', () => {});  // it comes just before its scan
    host.subscribe('scan', (scan) => this.panel?.plot(scan, host.latest('scan_raw')));
    host.references.subscribe(() => { this.show(); this.panel?.plot(null); });  // the picture of the other robot goes
  }

  private show() { this.panel?.show(this.status.now); }
}
