// Baut den englischen Trailer als FilmCraft-Projekt. Aufruf im Projektordner: node steam/quellen/trailer_en/schnitt.js
// Raster: 100 Schlaege je Minute, 60 Bilder je Sekunde: ein Takt = 144 Bilder. Jeder Schnitt sitzt auf der Musik (musik.cpp).
const fc = require('./fc.js'), path = require('path'), fs = require('fs');
const D = path.resolve('build/trailer').replace(/\\/g, '/') + '/', P = path.resolve('steam/quellen/trailer_en/Restfarbe_Trailer_English.fcproj'), T = 144, TICK = 254016000000 / 60;
// Szene, Takt von, Takt bis, erstes Bild in der Aufnahme, Lautstaerke der Spielgeraeusche in dB
const SCHNITT = [
  ['strasse', 0, 2, 60, 4], ['t2', 2, 3, 0], ['sw', 3, 4, 45, -4], ['malen', 4, 5.5, 175, -6], ['decke', 5.5, 6, 20, -2], ['handeln', 6, 7, 50, 0],
  ['suppe', 7, 8.5, 58, 2], ['drache_bitte', 8.5, 10, 4, 0], ['drache_nein', 10, 11.5, 345, 0], ['drache_malen', 11.5, 13, 40, -6], ['drache_wand', 13, 14, 4, 2],
  ['farbe', 14, 16, 54, -6], ['rad_bitte', 16, 17, 4, -3], ['rad_malen', 17, 18, 40, -3], ['rad_juri', 18, 19, 4, -3],
  ['toepfern', 19, 19.5, 40, -2], ['stapeln', 19.5, 20, 60, -2], ['fangen', 20, 20.5, 60, -2], ['giessen', 20.5, 21, 10, -2],
  ['spruehen', 21, 21.5, 90, -4], ['nacht', 21.5, 22, 20, -2], ['auktion', 22, 22.5, 60, -2], ['ausstellung', 22.5, 23, 10, -2],
  ['kamera', 23, 23.25, 30, -2], ['stadt', 23.25, 23.5, 60, -4], ['regen', 23.5, 23.75, 60, -4], ['dachs', 23.75, 24, 60, -2], ['t3', 24, 25, 0], ['schluss', 25, 28, 4, -8]];
const namen = [...new Set(SCHNITT.map(s => s[0]).concat('t1'))], ton = SCHNITT.filter(s => s[4] !== undefined).map(s => s[0]);
const [folge, im] = fc(['--save-as', P], [['file.newSequence', { name: 'Restfarbe Trailer English', width: 1920, height: 1080, fps: 60, video: 3, audio: 3 }], ['file.import', { paths: namen.map(n => D + n + '.mp4').concat(ton.map(n => D + n + '.wav'), D + 'musik.wav') }]]);
if (im.errors.length) throw new Error(JSON.stringify(im.errors));
const bild = Object.fromEntries(namen.map((n, i) => [n, im.items[i]])), klang = Object.fromEntries(ton.map((n, i) => [n, im.items[namen.length + i]])), musik = im.items[im.items.length - 1];
const lege = (item, track, von, bis, ein) => ['timeline.place', { item, track, frame: Math.round(von * T), sourceIn: { frame: ein }, duration: { frame: Math.round((bis - von) * T) } }];
const legen = SCHNITT.map(([n, v, b, e]) => lege(bild[n], 'V1', v, b, e)); legen.push(['timeline.place', { item: bild.t1, track: 'V2', frame: 66, sourceIn: { frame: 0 }, duration: { frame: 204 } }], lege(musik, "A1", 0, 28, 0)); const erst = legen.length;
for (const [n, v, b, e, db] of SCHNITT) if (db !== undefined) legen.push(lege(klang[n], 'A2', v, b, e));
const clips = fc(['--project', P, '--save'], legen).map(r => r.clips[0]);
// Tafeln weich ein und aus, die Schrift ueber der Strasse mit "Screen", am Ende ins Schwarze
const taten = [], kurve = (clip, start, punkte) => { for (const [f, w] of punkte) taten.push(['effects.setParam', { clip, effect: 'opacity', param: 'opacity', value: w, time: (start + f) * TICK, keyframe: true }]); };
const von = n => clips[SCHNITT.findIndex(s => s[0] === n)];
kurve(von('strasse'), 0, [[0, 0], [50, 100]]); kurve(clips[SCHNITT.length], 66, [[0, 0], [26, 100], [172, 100], [203, 0]]); taten.push(['effects.setParam', { clip: clips[SCHNITT.length], effect: 'opacity', param: 'blend', value: 'Screen' }]);
kurve(von('t2'), 2 * T, [[0, 0], [10, 100], [132, 100], [143, 0]]); kurve(von('t3'), 24 * T, [[8, 0], [22, 100], [130, 100], [143, 0]]); kurve(von('schluss'), 25 * T, [[372, 100], [430, 0]]);
let i = erst; for (const s of SCHNITT) if (s[4] !== undefined) { taten.push(['effects.setParam', { clip: clips[i], effect: 'volume', param: 'level', value: s[4] - 3 }]); i++; }
taten.push(['effects.setParam', { clip: clips[erst - 1], effect: 'volume', param: 'level', value: -2 }], ['sequence.inspect']); const r = fc(['--project', P, '--save'], taten).pop(); console.log('Bilder:', r.durationFrames, 'Clips:', r.video[0].items.length, r.audio[1].items.length, P);
