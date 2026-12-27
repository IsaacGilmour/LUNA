// Open-Meteo's global marine grid is about 8 km. Reject distant cells inland.
function nearby(lat, lon, cellLat, cellLon) {
  var dy = lat - cellLat;
  var dx = ((lon - cellLon + 540) % 360 - 180) * Math.cos(lat * Math.PI / 180);
  return (dx * dx + dy * dy) * 111 * 111 <= 25 * 25;
}

function valid(value) {
  return typeof value === 'number' && isFinite(value);
}

// Signed UTC minutes are compact, with positive values for high water.
// Interpolate a local extremum from the surrounding hourly sea levels.
// Flat peaks use their midpoint. Never interpolate across missing samples.
function predictions(response, lat, lon, now) {
  if (!valid(response.latitude) || !valid(response.longitude)) {
    throw new Error('Missing marine grid coordinates');
  }
  if (!nearby(lat, lon, response.latitude, response.longitude)) return [];

  var hourly = response.hourly;
  var level = hourly.sea_level_height_msl;
  var time = hourly.time;
  if (!Array.isArray(level) || !Array.isArray(time) || level.length !== time.length ||
      level.length < 3) {
    throw new Error('Incomplete marine forecast');
  }
  var events = [];
  for (var i = 1; i + 1 < level.length && events.length < 16; ++i) {
    if (!valid(level[i - 1]) || !valid(level[i])) continue;
    var start = i;
    while (level[i + 1] === level[start]) ++i;
    if (!valid(level[i + 1]) || !valid(time[start]) ||
        time[start] - time[start - 1] !== 3600 ||
        time[i + 1] - time[start] !== (i - start + 1) * 3600) continue;

    var left = level[start - 1] - level[start];
    var right = level[i + 1] - level[i];
    if (left * right <= 0) continue;
    var offset = start === i ? 0.5 * (left - right) / (left + right) : (i - start) / 2;
    var minute = Math.round(time[start] / 60 + 60 * offset);
    if (minute >= now) events.push(left < 0 ? minute : -minute);
  }
  return events;
}

module.exports = predictions;
