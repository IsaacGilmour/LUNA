var keys = require('message_keys');
var predictions = require('./tides');
var busy = false;

function send(message) {
  busy = false;
  Pebble.sendAppMessage(message, null, function () {
    console.log('Moonwake: watch did not receive the almanac');
  });
}

function forecast(position) {
  // A hundredth of a degree is finer than the marine model's resolution.
  var lat = Math.round(position.coords.latitude * 100);
  var lon = Math.round(position.coords.longitude * 100);
  var message = { Latitude: lat, Longitude: lon, Status: 0 };
  var url = 'https://marine-api.open-meteo.com/v1/marine?latitude=' + (lat / 100) +
    '&longitude=' + (lon / 100) + '&hourly=sea_level_height_msl&timeformat=unixtime' +
    '&past_days=1&forecast_days=4&cell_selection=sea';

  function unavailable() {
    console.log('Moonwake: using cached tides if still local');
    send(message);
  }
  function loaded() {
    if (request.status !== 200) return unavailable();
    try {
      var times = predictions(JSON.parse(request.responseText), lat / 100, lon / 100,
                              Math.floor(Date.now() / 60000));
      for (var i = 0; i < times.length; ++i) message[keys.Tide + i] = times[i];
      message.Status = 1;
      console.log('Moonwake: received ' + times.length + ' tide estimates');
    } catch (err) {
      return unavailable();
    }
    send(message);
  }
  var request;
  try {
    request = new XMLHttpRequest();
    request.onerror = request.ontimeout = unavailable;
    request.onload = loaded;
    request.open('GET', url);
    request.timeout = 15000;
    request.send();
  } catch (err) {
    unavailable();
  }
}

function refresh() {
  if (busy) return;
  busy = true;
  function noLocation(err) {
    // Also signal JS readiness on a temporary failure, so the watch can ask
    // again on reconnection. Only permission denial clears the saved fix.
    send({ Status: err.code === 1 ? -1 : -2 });
    console.log('Moonwake: location unavailable');
  }
  try {
    navigator.geolocation.getCurrentPosition(forecast, noLocation,
      { enableHighAccuracy: false, maximumAge: 900000, timeout: 15000 });
  } catch (err) {
    noLocation(err);
  }
}

Pebble.addEventListener('ready', refresh);
Pebble.addEventListener('appmessage', function (event) {
  if (event.payload.Refresh) refresh();
});
