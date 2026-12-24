// Steuert FilmCraft ueber seine Kommandozeile: ein Stapel Befehle, zurueck kommen die Antworten in derselben Reihenfolge.
const { spawnSync } = require('child_process');
module.exports = function (args, befehle) {
  const r = spawnSync('C:/Program Files/ArtCraft/FilmCraft/filmcraft-cli.exe', ['--compact', ...args, 'run', '-'], { input: befehle.map(([id, params]) => JSON.stringify({ id, params: params || {} })).join('\n') + '\n', maxBuffer: 1 << 28, encoding: 'utf8' });
  const a = r.stdout.split('\n').filter(z => z.trim()).map(z => JSON.parse(z)); const f = a.find(z => !z.ok); if (f || a.length !== befehle.length) throw new Error(JSON.stringify(f || r.stderr).slice(0, 900)); return a.map(z => z.result);
};
