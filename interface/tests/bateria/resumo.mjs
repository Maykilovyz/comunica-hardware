import { readFileSync } from 'node:fs';
const arqs = process.argv.slice(2).filter(a => !a.startsWith('--'));
const so = (process.argv.find(a => a.startsWith('--cat=')) || '').slice(6);
const max = Number((process.argv.find(a => a.startsWith('--max=')) || '--max=6').slice(6));
const todos = arqs.flatMap(a => JSON.parse(readFileSync(a, 'utf8')));
const porCat = {};
for (const p of todos) {
  if (so && !so.split(',').includes(p.cat)) continue;
  const chave = p.alvo.replace(/\d+(\.\d+)?/g, '#') + ' :: ' + p.msg.replace(/\d+(\.\d+)?/g, '#');
  ((porCat[p.cat] ||= {})[chave] ||= { n: 0, ex: p, combos: new Set() }).n++;
  porCat[p.cat][chave].combos.add(p.combo.split(' · ')[0]);
}
const ordem = Object.entries(porCat).sort((a, b) => Object.keys(b[1]).length - Object.keys(a[1]).length);
for (const [cat, grupos] of ordem) {
  const gs = Object.values(grupos).sort((a, b) => b.n - a.n);
  console.log(`\n## ${cat}: ${gs.length} tipos, ${gs.reduce((s, g) => s + g.n, 0)} ocorrências`);
  for (const g of gs.slice(0, max)) console.log(`  [${g.n}x] ${g.ex.alvo} — ${g.ex.msg}\n        ex: ${g.ex.combo}  | telas: ${[...g.combos].slice(0, 6).join(', ')}${g.combos.size > 6 ? '…' : ''}`);
}
