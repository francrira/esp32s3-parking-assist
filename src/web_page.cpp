#include "web_page.h"

static const char INDEX_HTML[] PROGMEM = R"HTML(
<!doctype html>
<html>
<head>
  <meta charset="utf-8"/>
  <meta name="viewport" content="width=device-width,initial-scale=1"/>
  <title>ESP32-S3 Parking Assist</title>
  <style>
    body { font-family: Arial, sans-serif; margin: 16px; }
    .card { max-width: 720px; padding: 16px; border: 1px solid #ddd; border-radius: 12px; }
    .row { display: flex; gap: 12px; flex-wrap: wrap; }
    .box { flex: 1; min-width: 220px; padding: 12px; border: 1px solid #eee; border-radius: 10px; }
    .big { font-size: 44px; font-weight: 700; }
    .pill { display: inline-block; padding: 6px 10px; border-radius: 999px; font-weight: 700; }
    .safe { background: #e7f7ec; color: #136f2d; }
    .warn { background: #fff4df; color: #8a5a00; }
    .dang { background: #ffe6e6; color: #9b1c1c; }
    .muted { color: #666; }
    .mono { font-family: ui-monospace, SFMono-Regular, Menlo, Consolas, monospace; }
  </style>
</head>
<body>
  <div class="card">
    <h2>ESP32-S3 Parking Assist</h2>

    <div class="row">
      <div class="box">
        <div class="muted">Distance</div>
        <div class="big" id="dist">--.- cm</div>
        <div id="zonePill" class="pill">--</div>
      </div>

      <div class="box">
        <div class="muted">DHT11</div>
        <div class="big"><span id="temp">--.-</span>°C</div>
        <div>Humidity: <span id="hum">--</span>%</div>
      </div>
    </div>

    <div class="row" style="margin-top:12px;">
      <div class="box">
        <div class="muted">Joystick</div>
        <div class="mono">X: <span id="jx">0</span></div>
        <div class="mono">Y: <span id="jy">0</span></div>
        <div class="mono">Button: <span id="jb">false</span></div>
      </div>

      <div class="box">
        <div class="muted">System</div>
        <div class="mono">Beeper: <span id="beep">false</span></div>
        <div class="mono">B37: <span id="b37">null</span></div>
        <div class="mono">Last update: <span id="ts">--</span></div>
      </div>

      <div class="box">
        <div class="muted">Room Light (B30)</div>
        <div class="big" id="rl">--</div>
        <div class="muted">Mode switches BRIGHT/DARK</div>
      </div>
    </div>

    <p class="muted" style="margin-top:12px;">
      Updates automatically by polling <span class="mono">/api/status</span>.
    </p>
  </div>

<script>
function setZonePill(zone) {
  const pill = document.getElementById('zonePill');
  pill.className = 'pill';
  pill.textContent = zone;

  if (zone === 'SAFE') pill.classList.add('safe');
  else if (zone.startsWith('WARN')) pill.classList.add('warn');
  else if (zone.startsWith('DANGER') || zone.startsWith('CRITICAL')) pill.classList.add('dang');
  else pill.classList.add('warn');
}

async function tick(){
  try {
    const r = await fetch('/api/status', {cache:'no-store'});
    const j = await r.json();

    document.getElementById('dist').textContent =
      (j.dist_cm === null) ? '--.- cm' : (j.dist_cm.toFixed(1) + ' cm');

    setZonePill(j.zone || '--');

    document.getElementById('temp').textContent =
      (j.temp_c === null) ? '--.-' : j.temp_c.toFixed(1);

    document.getElementById('hum').textContent =
      (j.hum_pct === null) ? '--' : j.hum_pct;

    document.getElementById('jx').textContent = j.joy_x;
    document.getElementById('jy').textContent = j.joy_y;
    document.getElementById('jb').textContent = j.joy_btn;

    document.getElementById('beep').textContent = j.beep_on;
    document.getElementById('b37').textContent = j.b37_addr;

    document.getElementById('rl').textContent = (j.room_light || '--');

    // Optional: auto dark theme (enable if you want)
    // if (j.room_light === 'DARK') {
    //   document.body.style.background = '#111';
    //   document.body.style.color = '#eee';
    // } else {
    //   document.body.style.background = '';
    //   document.body.style.color = '';
    // }

    document.getElementById('ts').textContent = new Date().toLocaleTimeString();
  } catch(e) {
    document.getElementById('ts').textContent = 'fetch failed';
  }
}
setInterval(tick, 300);
tick();
</script>
</body>
</html>
)HTML";

const char* web_index_html() {
  return INDEX_HTML;
}
