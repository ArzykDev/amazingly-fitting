var Clay = require('@rebble/clay');
var clayConfig = require('./config');
var READING = require('message_keys').Reading;
var clay = new Clay(clayConfig, null, { autoHandleEvents: false });

// Icon digits, in the order of READING_ICONS in main.c. 0 is the generic icon.
var CONDITION_ICONS = {
  sun: 1, partly_cloudy: 2, cloudy: 2, unknown: 2, light_rain: 3, heavy_rain: 3,
  light_snow: 4, heavy_snow: 4, rain_and_snow: 4
};
var CATEGORY_ICONS = { weather: 2, phone: 5, calendar: 6 };

var wanted = 0;           // bit 0 weather, bits 1-5 complications
var weather, preferences; // subscriptions
var complications = [];
var values = {};          // reading number -> { text, until }
var timer;
var unavailable = false;  // that error, unlike others, ends the subscription

// One message for everything that changes together, so the watch never has two in flight.
function send() {
  clearTimeout(timer);
  timer = setTimeout(function () {
    var message = {};
    for (var i in values) {
      if (!values[i].until || values[i].until > Date.now()) message[READING + Number(i)] = values[i].text;
    }
    if (!Object.keys(message).length) return;
    Pebble.sendAppMessage(message, function () {}, function () { console.log('Sending readings failed'); });
  }, 300);
}

function textOf(shapes, name) {
  return shapes && shapes[name] ? shapes[name].text : '';
}

// The watch keeps 22 bytes of UTF-8 and draws nothing if a character is cut in half.
function clip(text) {
  var out = '', bytes = 0;
  Array.from(text.replace(/\s+/g, ' ').trim()).every(function (c) {
    bytes += unescape(encodeURIComponent(c)).length;
    if (bytes <= 22) out += c;
    return bytes <= 22;
  });
  return out;
}

function valueOf(shapes) {
  var number = shapes && shapes.numericValue;
  var time = shapes && shapes.timestamp; // the only shape sunrise and sunset have
  var text = textOf(shapes, 'shortText') ||
    (number ? Math.round(number.value * 10) / 10 + (number.unit || '') : '') ||
    (time ? new Date(time.value * 1000).toTimeString().slice(0, 5) : '') || textOf(shapes, 'longText');
  return clip(text.replace(/°[CF]$/, '°').replace(/^(\d+)%$/, '$1')); // bare numbers can use the LECO font
}

function subscribe(i, reading) {
  var isWeather = reading.category === 'weather';
  var answered = false;
  return Pebble.subscribeToSource({
    category: reading.category,
    item: reading.item,
    properties: isWeather ? [reading.property, 'condition_code'] : [reading.property],
    onData: function (envelope) {
      answered = true;
      var instance = envelope.instances[reading.index];
      var properties = instance ? instance.properties : {};
      var value = valueOf(properties[reading.property]);
      var code = properties.condition_code;
      var icon = (isWeather && CONDITION_ICONS[textOf(code, 'longText') || textOf(code, 'shortText')]) ||
        CATEGORY_ICONS[reading.category] || 0;
      var text = value && icon + value;
      var changed = !values[i] || values[i].text !== text;
      values[i] = { text: text, until: envelope.validUntilMs };
      if (changed) send();
    },
    onError: function (e) {
      // The subscription goes on. Before any data, or without permission, the watch may still show the
      // previous source's value, so blank it; otherwise let the last value expire after 3 hours.
      delete values[i];
      if (!answered || e.code === 'PERMISSION_DENIED') {
        values[i] = { text: '' };
        send();
      }
      if (e.code === 'PLUGIN_UNAVAILABLE') unavailable = true;
      console.log(reading.category + '/' + reading.item + ': ' + e.code);
    }
  });
}

function stopComplications() {
  complications.forEach(function (s) { s.unsubscribe(); });
  complications = [];
  for (var i = 1; i <= 5; i++) delete values[i];
}

function onPreferences(envelope) {
  stopComplications();
  for (var i = 1; i <= 5; i++) {
    if (!(wanted & (1 << i))) continue;
    // instanceId is the position in the Pebble app's list; empty positions are left out.
    var p = (envelope.instances.filter(function (x) { return x.instanceId === String(i - 1); })[0] || {}).properties;
    if (!p) {
      values[i] = { text: '' };
      send();
      continue;
    }
    complications.push(subscribe(i, {
      category: textOf(p.category, 'shortText'),
      item: textOf(p.item, 'shortText'),
      index: p.index && p.index.numericValue ? p.index.numericValue.value : 0,
      property: textOf(p.property, 'shortText')
    }));
  }
}

function resubscribe() {
  if (weather) weather.unsubscribe();
  if (preferences) preferences.unsubscribe();
  weather = preferences = null;
  unavailable = false;
  stopComplications();
  delete values[0];
  if (wanted & 1) {
    weather = subscribe(0, { category: 'weather', item: 'location', index: 0, property: 'temperature' });
  }
  if (wanted > 1) {
    preferences = Pebble.subscribeToSource({
      category: 'preferences',
      item: 'complications',
      onData: onPreferences,
      onError: function (e) { console.log('preferences/complications: ' + e.code); }
    });
  }
}

// The watch decides which readings are needed; ping it so it can ask now that JS is up.
Pebble.addEventListener('ready', function () {
  Pebble.sendAppMessage({ RequestReadings: 1 });
});

Pebble.addEventListener('appmessage', function (e) {
  var mask = e.payload.RequestReadings;
  if (mask === undefined || !Pebble.subscribeToSource) return; // needs Pebble app 2.0.0
  if (mask === wanted && !unavailable) return send();
  wanted = mask;
  resubscribe();
});

// "Phone battery level". Plugins give no display names, so this tidies up their identifiers.
function nameOf(p) {
  var index = p.index && p.index.numericValue ? p.index.numericValue.value : 0;
  var name = (textOf(p.category, 'shortText') + ' ' + textOf(p.property, 'shortText')).replace(/[\W_]+/g, ' ').trim();
  return name.charAt(0).toUpperCase() + name.slice(1) + (index ? ' #' + (index + 1) : '');
}

function labelComplications(instances) {
  var names = {};
  instances.forEach(function (x) { names[x.instanceId] = nameOf(x.properties); });
  clay.config.forEach(function (section) {
    (section.items || []).forEach(function (item) {
      (item.options || []).forEach(function (option) {
        var slot = option.value - 10; // W_COMPLICATION_1 in main.c
        if (slot >= 0) option.label = 'Complication ' + (slot + 1) + ': ' + (names[slot] || 'not set');
      });
    });
  });
}

Pebble.addEventListener('showConfiguration', function () {
  var opened = false, subscription, timeout;
  function open(envelope) {
    if (opened) return;
    opened = true;
    clearTimeout(timeout);
    if (subscription) subscription.unsubscribe();
    if (envelope) labelComplications(envelope.instances);
    Pebble.openURL(clay.generateUrl());
  }
  if (!Pebble.subscribeToSource) return open();
  timeout = setTimeout(open, 1000); // the page must open even if the names never come
  subscription = Pebble.subscribeToSource({
    category: 'preferences',
    item: 'complications',
    onData: open,
    onError: function () { open(); }
  });
});

Pebble.addEventListener('webviewclosed', function (e) {
  if (!e || !e.response) return;
  Pebble.sendAppMessage(clay.getSettings(e.response), function () {}, function () { console.log('Sending settings failed'); });
});
