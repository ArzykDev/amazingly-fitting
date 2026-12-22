// Runs index.js against a fake Pebble object: node test.js
const Module = require('module'),
  assert = require('assert'),
  load = Module._load;
Module._load = function (n, ...a) {
  return n === '@rebble/clay'
    ? function (config) {
        this.config = config;
        this.generateUrl = () => 'page';
        this.getSettings = JSON.parse;
      }
    : n === 'message_keys'
      ? { Reading: 100 }
      : load.call(this, n, ...a);
};
const L = {},
  opened = [],
  subs = [],
  sent = [];
global.Pebble = {
  addEventListener: (n, f) => (L[n] = f),
  sendAppMessage: (m) => sent.push(m),
  openURL: (u) => opened.push(u),
  subscribeToSource: (o) => {
    const s = { o, live: true };
    subs.push(s);
    return { unsubscribe: () => (s.live = false) };
  },
};
require('./src/pkjs/index.js');
const tick = () => new Promise((r) => setTimeout(r, 350)),
  T = (t) => ({ shortText: { text: t } });
const find = (c, i) => subs.filter((s) => s.live && s.o.category === c && (!i || s.o.item === i));
const pref = (id, c, i, p) => ({
  instanceId: id,
  properties: { category: T(c), item: T(i), index: { numericValue: { value: 0 } }, property: T(p) },
});
const one = (p) => ({ instances: [{ instanceId: 'x', properties: p }] });
(async () => {
  L.ready();
  assert.deepEqual(sent.pop(), { RequestReadings: 1 });
  L.appmessage({ payload: { RequestReadings: 1 | 2 | 4 | 8 | 32 } });
  find('weather')[0].o.onData(
    one({ temperature: T('-3°C'), condition_code: { longText: { text: 'light_snow' } } }),
  );
  find('preferences')[0].o.onData({
    instances: [
      pref('0', 'weather', 'location', 'temperature'),
      pref('1', 'phone', 'phone_state', 'battery_level'),
      pref('2', 'x', 'y', 'z'),
    ],
  });
  find('phone')[0].o.onData(one({ battery_level: T('64%') }));
  find('x')[0].o.onData(one({ z: T('Příliš žluťoučký kůň') }));
  await tick();
  let m = sent.pop();
  assert.equal(sent.length, 0);
  assert.equal(m[100], '4-3°');
  assert.equal(m[102], '564');
  assert.equal(m[105], '');
  assert(m[103].startsWith('0Příliš') && Buffer.byteLength(m[103]) <= 23);
  assert(!(101 in m));
  find('phone')[0].o.onData(one({ battery_level: T('64%') }));
  await tick();
  assert.equal(sent.length, 0);
  L.appmessage({ payload: { RequestReadings: 47 } });
  await tick();
  assert.equal(sent.pop()[100], '4-3°');
  find('weather')[0].o.onError({ code: 'PERMISSION_DENIED' });
  L.appmessage({ payload: { RequestReadings: 47 } });
  await tick();
  assert.equal(sent.pop()[100], '');
  find('x')[0].o.onData({ validUntilMs: Date.now() - 1, instances: [{ properties: { z: T('old') } }] });
  await tick();
  assert(!(103 in sent.pop()));
  // A replaced complication that fails must not leave the old one's value on the watch.
  find('preferences')[0].o.onData({ instances: [pref('1', 'finance', 'stock', 'price')] });
  find('finance')[0].o.onError({ code: 'TIMEOUT' });
  await tick();
  assert.equal(sent.pop()[102], '');
  find('finance')[0].o.onData(
    one({ price: { timestamp: { value: new Date(2026, 0, 1, 7, 5).getTime() / 1000 } } }),
  );
  await tick();
  assert.equal(sent.pop()[102], '007:05');
  find('finance')[0].o.onError({ code: 'TIMEOUT' });
  await tick();
  assert.equal(sent.length, 0);
  const before = subs.length;
  find('finance')[0].o.onError({ code: 'PLUGIN_UNAVAILABLE' });
  L.appmessage({ payload: { RequestReadings: 47 } });
  assert(subs.length > before);
  L.appmessage({ payload: { RequestReadings: 0 } });
  assert.equal(subs.filter((s) => s.live).length, 0);
  // The settings page names the complications, and opens exactly once even without them.
  const options = require('./src/pkjs/config.js')[1].items.find((x) => x.messageKey === 'Slot2').options;
  const label = (v) => options.find((o) => o.value === v).label;
  L.showConfiguration();
  assert.equal(opened.length, 0);
  const second = pref('3', 'weather', 'location', 'temperature');
  second.properties.index.numericValue.value = 1;
  const names = find('preferences')[0].o;
  names.onData({ instances: [pref('0', 'phone', 'phone_state', 'battery_level'), second] });
  names.onData({ instances: [] });
  assert.equal(opened.length, 1);
  assert.equal(find('preferences').length, 0);
  assert.equal(label('10'), 'Complication 1: Phone battery level');
  assert.equal(label('11'), 'Complication 2: not set');
  assert.equal(label('13'), 'Complication 4: Weather temperature #2');
  assert.equal(label('9'), 'Weather');
  L.showConfiguration();
  await new Promise((r) => setTimeout(r, 1100));
  assert.equal(opened.length, 2);
  L.webviewclosed({ response: '{"Slot1":"10"}' });
  assert.deepEqual(sent.pop(), { Slot1: '10' });
  L.webviewclosed({});
  assert.equal(sent.length, 0);
  console.log('ok');
})();
