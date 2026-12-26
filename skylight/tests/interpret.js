// Guard against reading a scene name or a true brightness from SIG model fields.
const {readFileSync}=require('fs'), {runInNewContext}=require('vm'), assert=require('assert');
const source=readFileSync(__dirname+'/../app/status.js','utf-8');
const finding=runInNewContext(source+'\nfinding',{ $:()=>({}) });
const t=(power,raw,k,id)=>[360,power,raw,raw,k,k,id,0];
const no=t(-1,-1,-1,-1),a=t(1,65535,10400,0),b=t(1,53083,10400,0),off=t(0,0,10400,0);
const c=t(1,65535,2400,5);
assert(finding([no]).includes('Keine Antwort'));
assert(finding([a,b,off]).includes('meldet «Aus»'));
assert(!finding([a,b,off]).includes('Zähler'));
assert(finding([a,b,b]).includes('Zähler'));
assert(finding([a,b,b]).includes('gleiche Szenennummer'));
assert(finding([a,a,a]).includes('nicht auf den Dimmschritt'));
assert(finding([a,b,c]).includes('Zuordnung'));
assert(!finding([a,b,c]).includes('Zähler'));
assert(finding([a,b,c]).includes('keine zuverlässige Prozentangabe'));
assert(finding([no,b,c]).includes('bestätigtes'));
assert(!finding([no,b,c]).includes('Zähler'));
console.log('Missing, off, unchanged, counter-like and varying fields distinguished.');
