var assert = require('assert');
var predictions = require('../src/pkjs/tides');
var start = 1704067200;
function forecast(heights, lat) {
  return {
    latitude: lat === undefined ? 50.75 : lat, longitude: -1.08,
    hourly: {
      time: heights.map(function (_, i) { return start + i * 3600; }),
      sea_level_height_msl: heights
    }
  };
}

var now = start / 60;
var sea = forecast([1, 2, 1, 0, -2, -1, 0, 2, 2, 0]);
assert.deepStrictEqual(predictions(sea, 50.78, -1.1, now),
                       [now + 60, -(now + 250), now + 450]);
assert.deepStrictEqual(predictions(sea, 50.78, -1.1, now + 251), [now + 450]);
assert.deepStrictEqual(predictions(sea, 52.5, -1.1, now), []);
assert.deepStrictEqual(predictions(forecast([1, null, 3, null, 1]), 50.78, -1.1, now), []);
assert.deepStrictEqual(predictions(forecast([1, 1, 1, 1, 1]), 50.78, -1.1, now), []);
assert.deepStrictEqual(predictions(forecast([1, 2, 2, 3, 4]), 50.78, -1.1, now), []);

var gap = forecast([0, 1, 0]);
gap.hourly.time[1] += 900;
assert.deepStrictEqual(predictions(gap, 50.78, -1.1, now), []);
assert.throws(function () { predictions({}, 50.78, -1.1, now); });
var many = forecast(Array.from({ length: 120 }, function (_, i) { return i % 2; }));
assert.strictEqual(predictions(many, 50.78, -1.1, now).length, 16);

// Exercise the real phone entry point with no network access or location data.
var handlers = {};
var message, request, locationError;
require('vm').runInNewContext(require('fs').readFileSync('src/pkjs/index.js', 'utf8'), {
  require: function (name) {
    if (name === 'message_keys') return { Tide: 10000 };
    if (name === './tides') return predictions;
    throw new Error(name);
  },
  Date: { now: function () { return start * 1000; } },
  Pebble: {
    addEventListener: function (name, callback) { handlers[name] = callback; },
    sendAppMessage: function (data) { message = data; }
  },
  navigator: { geolocation: { getCurrentPosition: function (success, failure) {
    if (locationError) return failure({ code: locationError });
    success({ coords: { latitude: 50.78123, longitude: -1.10345 } });
  } } },
  XMLHttpRequest: function () {
    request = this;
    this.open = function (method, url) { this.url = url; };
    this.send = function () {};
  }
});
handlers.ready();
assert(request.url.startsWith('https://marine-api.open-meteo.com/v1/marine?latitude=50.78&longitude=-1.1&'));
request.status = 200;
request.responseText = JSON.stringify(sea);
request.onload();
assert.strictEqual(message.Status, 1);
assert.strictEqual(message.Latitude, 5078);
assert.strictEqual(message.Longitude, -110);
assert.strictEqual(message[10000], now + 60);
assert.strictEqual(message[10001], -(now + 250));
var refresh = { payload: { Refresh: 1 } };
handlers.appmessage(refresh);
request.ontimeout();
assert.strictEqual(message.Status, 0);
assert.strictEqual(message.Latitude, 5078);
assert.strictEqual(message[10000], undefined);
locationError = 3;
handlers.appmessage(refresh);
assert.strictEqual(message.Status, -2);
locationError = 1;
handlers.appmessage(refresh);
assert.strictEqual(message.Status, -1);
assert.strictEqual(message.Latitude, undefined);
