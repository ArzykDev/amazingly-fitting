var Clay = require('@rebble/clay');
var clayConfig = require('./config');
var clay = new Clay(clayConfig);

function fetchWeather() {
  navigator.geolocation.getCurrentPosition(function (pos) {
    var xhr = new XMLHttpRequest();
    xhr.onload = function () {
      if (this.status !== 200) {
        console.log('Weather error: HTTP ' + this.status);
        return;
      }
      var current = JSON.parse(this.responseText).current;
      Pebble.sendAppMessage({
        WeatherTemp: Math.round(current.temperature_2m * 10),
        WeatherCode: current.weather_code
      });
    };
    xhr.onerror = xhr.ontimeout = function () {
      console.log('Weather request failed');
    };
    xhr.open('GET', 'https://api.open-meteo.com/v1/forecast?latitude=' + pos.coords.latitude +
      '&longitude=' + pos.coords.longitude + '&current=temperature_2m,weather_code');
    xhr.timeout = 15000;
    xhr.send();
  }, function (err) {
    console.log('Location error: ' + err.message);
  }, { timeout: 15000, maximumAge: 600000 });
}

// The watch decides whether weather is needed; ping it so it can ask now that JS is up.
Pebble.addEventListener('ready', function () {
  Pebble.sendAppMessage({ RequestWeather: 1 });
});

Pebble.addEventListener('appmessage', function (e) {
  if (e.payload.RequestWeather) fetchWeather();
});
