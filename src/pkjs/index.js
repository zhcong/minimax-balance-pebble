var API_URL_CN = 'https://www.minimaxi.com/v1/token_plan/remains';
var API_URL_IO = 'https://www.minimax.io/v1/token_plan/remains';

var CONFIG_HTML =
'<!DOCTYPE html><html><head><meta charset="utf-8"><title>MiniMax Settings</title>' +
'<style>body{font-family:-apple-system,sans-serif;background:#181E25;color:#e0e0e0;margin:0;padding:20px}' +
'h1{font-size:20px;color:#e53935;margin-bottom:24px}' +
'label{display:block;font-size:14px;margin-bottom:6px;color:#aaa}' +
'input,select{width:100%;padding:10px;border:1px solid #444;border-radius:8px;background:#2a2a2a;color:#fff;font-size:14px;box-sizing:border-box}' +
'button{width:100%;padding:12px;margin-top:24px;background:#e53935;color:#fff;border:none;border-radius:8px;font-size:16px}' +
'</style></head><body><h1>MiniMax Code Plan</h1>' +
'<label for="k">Subscription Key</label><input type="text" id="k" placeholder="Enter your Subscription Key">' +
'<label for="r" style="margin-top:16px">Region</label><select id="r"><option value="cn">China (minimaxi.com)</option><option value="io">Overseas (minimax.io)</option></select>' +
'<label for="t" style="margin-top:16px">Theme</label><select id="t"><option value="0">A - Classic Red</option><option value="1">D - Dark + Accent</option></select>' +
'<button onclick="save()">Save</button>' +
'<p id="msg" style="text-align:center;margin-top:16px;font-size:14px"></p>' +
'<script>var m=document.getElementById("msg");' +
'var savedKey="__API_KEY__";var savedTheme="__THEME__";var savedRegion="__REGION__";' +
'if(savedKey){document.getElementById("k").value=savedKey;m.style.color="#4caf50";m.textContent="Key loaded"}' +
'else{m.style.color="#e53935";m.textContent="No key saved"}' +
'if(savedTheme)document.getElementById("t").value=savedTheme;' +
'if(savedRegion)document.getElementById("r").value=savedRegion;' +
'function save(){var k=document.getElementById("k").value.trim();var t=document.getElementById("t").value;var r=document.getElementById("r").value;' +
'if(!k){m.style.color="#e53935";m.textContent="Please enter a Subscription Key";return;}' +
'm.style.color="#4caf50";m.textContent="Saved! Closing...";' +
'setTimeout(function(){document.location="pebblejs://close#"+encodeURIComponent(JSON.stringify({api_key:k,theme:t,region:r}))},500)}</script>' +
'</body></html>';

function getConfigUrl() {
  var key = getApiKey();
  var theme = getTheme();
  var region = getRegion();
  var html = CONFIG_HTML.replace('__API_KEY__', key).replace('__THEME__', theme).replace('__REGION__', region);
  return 'data:text/html;charset=utf-8,' + encodeURIComponent(html);
}

function getApiKey() {
  return localStorage.getItem('mm_key') || '';
}

function getTheme() {
  return localStorage.getItem('mm_theme') || '0';
}

function getRegion() {
  return localStorage.getItem('mm_region') || 'io';
}

function getApiUrl() {
  return getRegion() === 'io' ? API_URL_IO : API_URL_CN;
}

function fetchBalance() {
  var apiKey = getApiKey();

  if (!apiKey) {
    sendToWatch({ KEY_STATUS: 'Open Settings' });
    return;
  }

  sendToWatch({ KEY_STATUS: 'Loading...' });

  var xhr = new XMLHttpRequest();
  xhr.open('GET', getApiUrl(), true);
  xhr.setRequestHeader('Authorization', 'Bearer ' + apiKey);
  xhr.setRequestHeader('Content-Type', 'application/json');
  xhr.timeout = 10000;

  xhr.onload = function () {
    if (xhr.status === 200) {
      try {
        var resp = JSON.parse(xhr.responseText);
        console.log('API response: ' + JSON.stringify(resp));

        if (resp.base_resp && resp.base_resp.status_code !== 0) {
          sendToWatch({ KEY_STATUS: resp.base_resp.status_msg || 'API Error' });
          return;
        }

        if (resp.model_remains && resp.model_remains.length > 0) {
          var general = null;
          for (var i = 0; i < resp.model_remains.length; i++) {
            if (resp.model_remains[i].model_name === 'general') {
              general = resp.model_remains[i];
              break;
            }
          }
          if (!general) general = resp.model_remains[0];

          // API returns remaining %, convert to usage %
          var intervalPct = 100 - (general.current_interval_remaining_percent || 0);
          var weeklyPct = 100 - (general.current_weekly_remaining_percent || 0);

          // Format interval remaining time
          var intervalMs = general.remains_time || 0;
          var intervalH = Math.floor(intervalMs / 3600000);
          var intervalM = Math.floor((intervalMs % 3600000) / 60000);
          var intervalTime = intervalH + 'h ' + intervalM + 'm';

          // Format weekly remaining time
          var weeklyMs = general.weekly_remains_time || 0;
          var weeklyH = Math.floor(weeklyMs / 3600000);
          var weeklyTime;
          if (weeklyH >= 24) {
            var d = Math.floor(weeklyH / 24);
            var h = weeklyH % 24;
            weeklyTime = d + 'd ' + h + 'h';
          } else {
            weeklyTime = weeklyH + 'h';
          }

          // Calculate reset time
          var now = Date.now();
          var remaining = general.end_time - now;
          var resetStr = '';
          if (remaining > 0) {
            var h = Math.floor(remaining / 3600000);
            var m = Math.floor((remaining % 3600000) / 60000);
            resetStr = h + 'h ' + m + 'm';
          } else {
            resetStr = 'Resetting...';
          }

          var theme = parseInt(getTheme(), 10);
          sendToWatch({
            KEY_INTERVAL_PCT: intervalPct,
            KEY_WEEKLY_PCT: weeklyPct,
            KEY_INTERVAL_TIME: intervalTime,
            KEY_WEEKLY_TIME: weeklyTime,
            KEY_RESET_TIME: resetStr,
            KEY_THEME: theme
          });
        } else {
          sendToWatch({ KEY_STATUS: 'Unknown format' });
        }
      } catch (e) {
        sendToWatch({ KEY_STATUS: 'Parse Error' });
      }
    } else {
      sendToWatch({ KEY_STATUS: 'HTTP ' + xhr.status });
    }
  };

  xhr.onerror = function () {
    sendToWatch({ KEY_STATUS: 'Network Error' });
  };

  xhr.ontimeout = function () {
    sendToWatch({ KEY_STATUS: 'Timeout' });
  };

  xhr.send();
}

function sendToWatch(data) {
  Pebble.sendAppMessage(data,
    function () { console.log('Sent: ' + JSON.stringify(data)); },
    function (err) { console.log('Send failed: ' + JSON.stringify(err)); }
  );
}

Pebble.addEventListener('ready', function () {
  console.log('PebbleKit JS ready');
  var apiKey = getApiKey();
  if (!apiKey) {
    Pebble.openURL(getConfigUrl());
  } else {
    fetchBalance();
  }
});

Pebble.addEventListener('appmessage', function (e) {
  if (e.payload.KEY_REQUEST !== undefined) {
    fetchBalance();
  }
});

Pebble.addEventListener('showConfiguration', function () {
  Pebble.openURL(getConfigUrl());
});

Pebble.addEventListener('webviewclosed', function (e) {
  console.log('webviewclosed: ' + e.response);
  if (e.response) {
    try {
      var config = JSON.parse(decodeURIComponent(e.response));
      console.log('config parsed: ' + JSON.stringify(config));
      if (config.api_key) {
        localStorage.setItem('mm_key', config.api_key);
        if (config.theme !== undefined) {
          localStorage.setItem('mm_theme', config.theme);
        }
        if (config.region !== undefined) {
          localStorage.setItem('mm_region', config.region);
        }
        console.log('saved, fetching balance');
        fetchBalance();
      }
    } catch (err) {
      console.log('Config parse error: ' + err);
    }
  }
});
