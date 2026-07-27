#pragma once

#include "gpio_controller.h"
#include <algorithm>
#include <httplib.h>
#include <pigpio.h>
#include <string>

// ---------------------------------------------------------------------------
// Embedded HTML/CSS/JS frontend (served at GET /)
// ---------------------------------------------------------------------------
static const char *HTML_PAGE = R"html(<!DOCTYPE html>
<html lang="de">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>WAGO GPIO Controller</title>
<style>
  :root {
    --bg:      #0f172a;
    --surface: #1e293b;
    --border:  #334155;
    --text:    #e2e8f0;
    --muted:   #94a3b8;
    --green:   #22c55e;
    --red:     #ef4444;
    --blue:    #3b82f6;
    --yellow:  #eab308;
    --radius:  8px;
  }
  * { box-sizing: border-box; margin: 0; padding: 0; }
  body { background: var(--bg); color: var(--text); font-family: 'Segoe UI', system-ui, sans-serif; min-height: 100vh; }
  header { background: var(--surface); border-bottom: 1px solid var(--border); padding: 16px 24px; display: flex; align-items: center; gap: 12px; }
  header h1 { font-size: 1.3rem; font-weight: 600; }
  header .badge { background: var(--green); color: #000; font-size: 0.7rem; font-weight: 700; padding: 2px 8px; border-radius: 999px; letter-spacing: 0.05em; }
  header .badge.red { background: var(--red); color: #fff; }
  .container { max-width: 1100px; margin: 0 auto; padding: 24px 16px; }
  .toolbar { display: flex; align-items: center; gap: 12px; margin-bottom: 20px; flex-wrap: wrap; }
  .toolbar label { font-size: 0.85rem; color: var(--muted); }
  .toolbar select { background: var(--surface); border: 1px solid var(--border); color: var(--text); border-radius: var(--radius); padding: 6px 10px; font-size: 0.85rem; cursor: pointer; }
  .toolbar button { padding: 7px 16px; border: none; border-radius: var(--radius); cursor: pointer; font-size: 0.85rem; font-weight: 600; transition: opacity .15s; }
  .toolbar button:hover { opacity: 0.85; }
  .btn-out  { background: var(--blue); color: #fff; }
  .btn-in   { background: var(--border); color: var(--text); }
  .btn-set1 { background: var(--green); color: #000; }
  .btn-set0 { background: var(--red);   color: #fff; }
  .grid { display: grid; grid-template-columns: repeat(auto-fill, minmax(200px, 1fr)); gap: 12px; }
  .pin-card {
    background: var(--surface);
    border: 1px solid var(--border);
    border-radius: var(--radius);
    padding: 14px;
    display: flex; flex-direction: column; gap: 8px;
    transition: border-color .2s;
  }
  .pin-card.high { border-color: var(--green); }
  .pin-card.pwm-active { border-color: var(--yellow); }
  .pin-header { display: flex; justify-content: space-between; align-items: center; }
  .pin-number { font-size: 1.1rem; font-weight: 700; }
  .pin-mode-badge {
    font-size: 0.65rem; font-weight: 700; padding: 2px 7px;
    border-radius: 999px; letter-spacing: 0.06em;
  }
  .mode-out { background: #1d4ed8; color: #fff; }
  .mode-in  { background: #334155; color: #94a3b8; }
  .mode-none{ background: #1e293b; color: #475569; border: 1px solid #334155; }
  .level-indicator {
    height: 6px; border-radius: 3px; background: var(--border);
    overflow: hidden;
  }
  .level-bar { height: 100%; width: 0%; background: var(--green); transition: width .3s; }
  .level-bar.low { background: var(--red); width: 6px; }
  .level-bar.high { background: var(--green); width: 100%; }
  .level-bar.pwm  { background: var(--yellow); }
  .level-text { font-size: 0.75rem; color: var(--muted); display: flex; justify-content: space-between; }
  .pin-actions { display: flex; gap: 6px; flex-wrap: wrap; }
  .pin-actions button { flex: 1; min-width: 60px; padding: 5px 4px; font-size: 0.75rem; border: none; border-radius: 5px; cursor: pointer; font-weight: 600; transition: opacity .15s; }
  .pin-actions button:hover { opacity: 0.8; }
  .pin-actions button:disabled { opacity: 0.3; cursor: not-allowed; }
  .log { background: var(--surface); border: 1px solid var(--border); border-radius: var(--radius); padding: 12px 14px; margin-top: 20px; max-height: 180px; overflow-y: auto; font-family: monospace; font-size: 0.78rem; color: #94a3b8; }
  .log .ok  { color: var(--green); }
  .log .err { color: var(--red); }
  .log .info{ color: var(--blue); }
</style>
</head>
<body>
<header>
  <h1>&#x1F4BB; RPi4 GPIO Controller</h1>
  <span id="conn-badge" class="badge red">OFFLINE</span>
  <span style="margin-left:auto; font-size:0.8rem; color:var(--muted)">Port 8080 &bull; webrelais</span>
</header>

<div class="container">

  <!-- Bulk toolbar -->
  <div class="toolbar">
    <label>Bulk-Aktion:</label>
    <select id="bulk-pin-select">
      <option value="">-- Pin w&auml;hlen --</option>
    </select>
    <button class="btn-set1" onclick="bulkSet(1)">HIGH</button>
    <button class="btn-set0" onclick="bulkSet(0)">LOW</button>
  </div>

  <!-- Pin grid -->
  <div class="grid" id="pin-grid"></div>

  <!-- Log -->
  <div class="log" id="log"><span class="info">[INFO] Verbindung wird aufgebaut...</span></div>
</div>

<script>
const PINS = [1,2,3,4,5,6,7,8,21,22,23,25,24,27,28,29];
const PIN_NAMES = {
  1: '14_PFC200',
  2: '15_PFC200',
  3: '16_PFC200',
  4: '17_CC100',
  5: '18_SPE_HVAC',
  6: '19_PFC300_VxWorks',
  7: '20_Pfc300_Debug',
  8: '21_PFC300',
  21: '14_PFC200',
  22: '15_PFC200',
  23: '16_PFC200',
  25: '17_CC100',
  24: '18_SPE_HVAC',
  27: '19_PFC300_VxWorks',
  28: '20_Pfc300_Debug',
  29: '21_PFC300'
};
let pinState = {}; // pin -> {mode, level, pwm}

// ---- Build initial grid ----
const grid = document.getElementById('pin-grid');
const bulkSel = document.getElementById('bulk-pin-select');
PINS.forEach(pin => {
  const card = document.createElement('div');
  card.className = 'pin-card';
  card.id = 'card-' + pin;
  card.innerHTML = `
    <div class="pin-header">
      <span class="pin-number">${PIN_NAMES[pin] || ('PIN ' + pin)}</span>
      <span class="pin-mode-badge mode-none" id="badge-${pin}">--</span>
    </div>
    <div class="level-indicator"><div class="level-bar" id="bar-${pin}"></div></div>
    <div class="level-text"><span id="level-${pin}">Unbekannt</span><span id="pwm-val-${pin}"></span></div>
    <div class="pin-actions">
      <button class="btn-set1" id="btn-high-${pin}" onclick="setVal(${pin},1)" disabled>HIGH</button>
      <button class="btn-set0" id="btn-low-${pin}"  onclick="setVal(${pin},0)" disabled>LOW</button>
    </div>`;
  grid.appendChild(card);

  const opt = document.createElement('option');
  opt.value = pin;
  opt.textContent = PIN_NAMES[pin] || ('PIN ' + pin);
  bulkSel.appendChild(opt);
});

// ---- API helpers ----
async function api(method, path, body) {
  const opts = { method, headers: {'Content-Type':'application/json'} };
  if (body !== undefined) opts.body = JSON.stringify(body);
  try {
    const r = await fetch('/api' + path, opts);
    return await r.json();
  } catch(e) { return {ok: false, error: String(e)}; }
}

function log(msg, cls='') {
  const el = document.getElementById('log');
  const line = document.createElement('div');
  line.className = cls;
  line.textContent = '[' + new Date().toLocaleTimeString() + '] ' + msg;
  el.appendChild(line);
  el.scrollTop = el.scrollHeight;
}

// ---- Actions ----
async function setVal(pin, value) {
  const r = await api('POST', '/gpio/' + pin + '/set', {value});
  if (r.ok) log('GPIO ' + pin + ' = ' + (value ? 'HIGH' : 'LOW'), 'ok');
  else       log('Fehler GPIO ' + pin + ': ' + r.error, 'err');
  refresh();
}

function bulkSet(v) {
  const pin = document.getElementById('bulk-pin-select').value;
  if (pin) setVal(parseInt(pin), v);
}

// ---- Status polling ----
async function refresh() {
  const r = await api('GET', '/gpio/status');
  const badge = document.getElementById('conn-badge');
  if (!r || r.error) { badge.textContent='OFFLINE'; badge.className='badge red'; return; }
  badge.textContent='ONLINE'; badge.className='badge';

  pinState = {};
  (r.pins || []).forEach(p => { pinState[p.pin] = p; });

  PINS.forEach(pin => {
    const ps   = pinState[pin];
    const card = document.getElementById('card-' + pin);
    const bar  = document.getElementById('bar-' + pin);
    const lvl  = document.getElementById('level-' + pin);
    const bdg  = document.getElementById('badge-' + pin);
    const pval = document.getElementById('pwm-val-' + pin);
    const bHigh= document.getElementById('btn-high-' + pin);
    const bLow = document.getElementById('btn-low-' + pin);

    if (!ps) {
      card.className = 'pin-card';
      bar.className = 'level-bar'; bar.style.width='0';
      lvl.textContent = 'Nicht konfiguriert';
      bdg.textContent = '--'; bdg.className = 'pin-mode-badge mode-none';
      pval.textContent = '';
      bHigh.disabled = bLow.disabled = true;
      return;
    }

    const isOut = ps.mode === 1; // PI_OUTPUT = 1
    const isHigh = ps.level === 1;
    const isPwm = ps.pwm >= 0;

    bdg.textContent  = isOut ? 'OUT' : 'IN';
    bdg.className    = 'pin-mode-badge ' + (isOut ? 'mode-out' : 'mode-in');
    bHigh.disabled   = !isOut;
    bLow.disabled    = !isOut;

    if (isPwm) {
      card.className   = 'pin-card pwm-active';
      bar.className    = 'level-bar pwm';
      bar.style.width  = (ps.pwm / 255 * 100) + '%';
      lvl.textContent  = 'PWM';
      pval.textContent = ps.pwm + '/255';
    } else {
      card.className   = 'pin-card' + (isHigh ? ' high' : '');
      bar.className    = 'level-bar ' + (isHigh ? 'high' : 'low');
      bar.style.width  = '';
      lvl.textContent  = isHigh ? 'HIGH (1)' : 'LOW (0)';
      pval.textContent = '';
    }
  });
}

setInterval(refresh, 1500);
refresh();
</script>
</body>
</html>
)html";

// ---------------------------------------------------------------------------
// WebServer – wraps cpp-httplib and handles all REST routes
// ---------------------------------------------------------------------------
class WebServer {
public:
    explicit WebServer(GpioController &gpio, int port = 8080)
        : gpio_(gpio), port_(port) {}

    void start() {
        // Serve frontend
        server_.Get("/", [](const httplib::Request &, httplib::Response &res) {
            res.set_content(HTML_PAGE, "text/html; charset=utf-8");
        });

        // GET /api/gpio/status  -> JSON
        server_.Get("/api/gpio/status",
                    [this](const httplib::Request &,
                           httplib::Response &res) {
            auto status = gpio_.getStatus();
            std::string json = "{\"ok\":true,\"pins\":[";
            bool first = true;
            for (auto &[pin, ps] : status) {
                if (!first) json += ",";
                first = false;
                json += "{\"pin\":" + std::to_string(pin) +
                        ",\"mode\":" + std::to_string(ps.mode) +
                        ",\"level\":" + std::to_string(ps.level) +
                        ",\"pwm\":" + std::to_string(ps.pwm) + "}";
            }
            json += "]}";
            res.set_content(json, "application/json");
        });

        // GET /api/gpio/:pin/get  -> read single pin
        server_.Get(R"(/api/gpio/(\d+)/get)",
                    [this](const httplib::Request &req,
                           httplib::Response &res) {
            int pin = std::stoi(req.matches[1]);
            int val = gpio_.getValue(pin);
            if (val < 0) {
                res.status = 400;
                res.set_content("{\"ok\":false,\"error\":\"Invalid pin\"}",
                                "application/json");
                return;
            }
            res.set_content("{\"ok\":true,\"pin\":" + std::to_string(pin) +
                            ",\"level\":" + std::to_string(val) + "}",
                            "application/json");
        });

        // POST /api/gpio/:pin/mode  body: {"mode":"in"|"out"}
        server_.Post(R"(/api/gpio/(\d+)/mode)",
                     [this](const httplib::Request &req,
                            httplib::Response &res) {
            int pin = std::stoi(req.matches[1]);
          if (gpio_.isFixedMappedPin(pin)) {
            res.status = 403;
            res.set_content(
              "{\"ok\":false,\"error\":\"Pin mode is fixed and cannot be changed\"}",
              "application/json");
            return;
          }
            // minimal JSON parse
            auto body = req.body;
            int mode = -1;
            if (body.find("\"out\"") != std::string::npos)
                mode = PI_OUTPUT;
            else if (body.find("\"in\"") != std::string::npos)
                mode = PI_INPUT;

            if (mode < 0) {
                res.status = 400;
                res.set_content(
                    "{\"ok\":false,\"error\":\"mode must be 'in' or 'out'\"}",
                    "application/json");
                return;
            }
            bool ok = gpio_.setMode(pin, mode);
            if (!ok) {
                res.status = 400;
                res.set_content("{\"ok\":false,\"error\":\"Invalid pin\"}",
                                "application/json");
                return;
            }
            res.set_content("{\"ok\":true}", "application/json");
        });

        // POST /api/gpio/:pin/set  body: {"value":0|1}
        server_.Post(R"(/api/gpio/(\d+)/set)",
                     [this](const httplib::Request &req,
                            httplib::Response &res) {
            int pin  = std::stoi(req.matches[1]);
            auto body = req.body;
            int value = -1;
            auto pos = body.find("\"value\"");
            if (pos != std::string::npos) {
                auto colon = body.find(':', pos);
                if (colon != std::string::npos)
                    value = std::stoi(body.substr(colon + 1));
            }
            if (value < 0 || value > 1) {
                res.status = 400;
                res.set_content(
                    "{\"ok\":false,\"error\":\"value must be 0 or 1\"}",
                    "application/json");
                return;
            }
            std::string err;
            bool ok = gpio_.setValue(pin, value, err);
            if (!ok) {
                res.status = 400;
                res.set_content("{\"ok\":false,\"error\":\"" + err + "\"}",
                                "application/json");
                return;
            }
            res.set_content("{\"ok\":true}", "application/json");
        });

        // POST /api/gpio/:pin/pwm  body: {"duty":0-255}
        server_.Post(R"(/api/gpio/(\d+)/pwm)",
                     [this](const httplib::Request &req,
                            httplib::Response &res) {
            int pin  = std::stoi(req.matches[1]);
            auto body = req.body;
            int duty = -1;
            auto pos = body.find("\"duty\"");
            if (pos != std::string::npos) {
                auto colon = body.find(':', pos);
                if (colon != std::string::npos)
                    duty = std::stoi(body.substr(colon + 1));
            }
            if (duty < 0 || duty > 255) {
                res.status = 400;
                res.set_content(
                    "{\"ok\":false,\"error\":\"duty must be 0-255\"}",
                    "application/json");
                return;
            }
            std::string err;
            bool ok = gpio_.setPwm(pin, duty, err);
            if (!ok) {
                res.status = 400;
                res.set_content("{\"ok\":false,\"error\":\"" + err + "\"}",
                                "application/json");
                return;
            }
            res.set_content("{\"ok\":true}", "application/json");
        });

        std::cout << "[WEB] HTTP-Server gestartet auf http://0.0.0.0:" << port_
                  << "\n";
        server_.listen("0.0.0.0", port_);
    }

    void stop() { server_.stop(); }

private:
    GpioController &gpio_;
    httplib::Server server_;
    int port_;
};
