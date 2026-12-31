import { Lds03Plugin, type Lds03Host } from './Lds03Plugin.ts';

const NAME = new URL(import.meta.url).searchParams.get('status') || 'LDS-03';  // the name of the status: ?status=<name> on the module URL

export default { lds03: (host: Lds03Host) => new Lds03Plugin(host, NAME) };
