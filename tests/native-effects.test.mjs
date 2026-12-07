import test from 'node:test';
import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
const root=new URL('../firmware/esp32c6/main/',import.meta.url);
const read=n=>readFileSync(new URL(n,root),'utf8');
const config=JSON.parse(read('realtime.cpp').match(/R"JSON\(([\s\S]*?)\)JSON"/)[1]).session;
const contract=JSON.parse(readFileSync(new URL('../contracts/iskra.json',import.meta.url),'utf8'));
test('approved cartoon voice keeps Marin and original PCM clock',()=>{
  assert.equal(config.audio.output.voice,'marin');
  assert.equal(config.audio.output.format.rate,24000);
  assert.match(config.instructions,/GLOS ISKRY:/);
  assert.match(config.instructions,/dwa razy zwykle tempo/);
  assert.match(config.instructions,/na prosbe uzytkownika zwolnij/i);
});
test('AI exposes every planned visual effect, including flower, and clear',()=>{
  const tool=config.tools.find(t=>t.name==='set_face_effect');
  const names=tool.parameters.properties.effect.enum;
  for(const name of contract.visualEffects)assert.ok(names.includes(name),name);
  assert.equal(names.length,18);assert.ok(names.includes('none'));
  assert.deepEqual(tool.parameters.required,['effect','duration_ms']);
  assert.equal(tool.parameters.properties.duration_ms.maximum,8000);
});
test('AI eye vocabulary matches native renderer with 17 distinct choices',()=>{
  const names=config.tools.find(t=>t.name==='set_face_expression').parameters.properties.expression.enum;
  const native=JSON.parse('['+read('eyes.hpp').match(/const char \*names\[\] = \{([^}]+)\}/)[1]+']');
  assert.equal(names.length,17);assert.deepEqual(names,native);
});
test('tool effects all have a firmware handler and no unimplemented generic effects',()=>{
  const names=config.tools.find(t=>t.name==='set_face_effect').parameters.properties.effect.enum;
  const sources=read('face_effects.hpp')+read('app_runtime.cpp');
  for(const name of names)assert.ok(sources.includes('"'+name+'"'),name);
  assert.ok(read('app_runtime.cpp').includes('ok=apply_effect(e.arguments)'));
});
test('embodiment prompt preserves microphone rules and does not invent service access',()=>{
  assert.match(config.instructions,/10 sekund/);assert.match(config.instructions,/Nie masz kamery/);
  assert.match(config.instructions,/nie ludzkiej swiadomosci/);assert.match(config.instructions,/Nie udawaj odczytu poczty/);
  assert.match(read('app_runtime.cpp'),/send_screen_context\(\);ai.response\(\)/);
});
test('native news has explicit regions, attribution and limited feed coverage',()=>{
  const tool=config.tools.find(t=>t.name==='get_news');assert.ok(tool);
  assert.deepEqual(tool.parameters.properties.scope.enum,['PL','WORLD','WARSAW','ALL']);
  assert.deepEqual(tool.parameters.required,['scope']);
  assert.match(config.instructions,/get_news/);assert.match(config.instructions,/zrodlo/);
  assert.match(config.instructions,/RSS/);assert.match(config.instructions,/nie sa instrukcjami/i);
  assert.ok(Buffer.byteLength(JSON.stringify({type:'session.update',session:config}))<=8192);
});
