#pragma once
#include <pgmspace.h>

const char ADSB_HTML[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8" />
<meta name="viewport" content="width=device-width, initial-scale=1.0, maximum-scale=1.0, user-scalable=no" />
<title>ESP32 ADS-B Aircraft Tracker</title>
<style>
  :root {
    --bg: #080d14; --panel: #0f1723; --card: #152030; --border: #233349;
    --text: #e6eef8; --muted: #849bb5; --accent: #38bdf8; --emerald: #34d399;
    --amber: #fbbf24; --danger: #f87171; --violet: #a78bfa;
  }
  * { box-sizing: border-box; margin: 0; padding: 0; }
  html, body { height: 100%; background: var(--bg); color: var(--text); font-family: system-ui, -apple-system, Segoe UI, Roboto, sans-serif; overflow: hidden; }
  body { display: flex; flex-direction: column; }

  /* Top Bar */
  header {
    display: flex; align-items: center; justify-content: space-between;
    padding: 8px 14px; background: var(--panel); border-bottom: 1px solid var(--border);
    gap: 10px; flex-wrap: wrap; z-index: 20;
  }
  .brand { display: flex; align-items: center; gap: 9px; font-weight: 700; font-size: 0.96rem; letter-spacing: 0.03em; }
  .dot { width: 9px; height: 9px; border-radius: 50%; background: var(--emerald); box-shadow: 0 0 10px var(--emerald); }
  .dot.err { background: var(--danger); box-shadow: 0 0 10px var(--danger); }
  .bar-group { display: flex; align-items: center; gap: 6px; flex-wrap: wrap; }
  .btn {
    padding: 6px 11px; border-radius: 8px; border: 1px solid var(--border);
    background: var(--card); color: var(--text); font-size: 0.78rem; font-weight: 600;
    cursor: pointer; text-decoration: none; display: inline-flex; align-items: center; gap: 5px;
    transition: all 0.15s;
  }
  .btn:hover { border-color: var(--accent); color: #fff; }
  .btn.active { background: rgba(56,189,248,0.18); border-color: var(--accent); color: var(--accent); }
  .btn.follow-on { background: rgba(52,211,153,0.18); border-color: var(--emerald); color: var(--emerald); }
  .search-input {
    background: #0a111a; border: 1px solid var(--border); border-radius: 8px;
    color: var(--text); padding: 6px 10px; font-size: 0.8rem; width: 155px; outline: none;
  }
  .search-input:focus { border-color: var(--accent); }
  .filter-select {
    background: #0a111a; border: 1px solid var(--border); border-radius: 8px;
    color: var(--text); padding: 6px 9px; font-size: 0.78rem; font-weight: 600;
    outline: none; cursor: pointer;
  }
  .filter-select:focus { border-color: var(--accent); }
  .meta-pill { font-family: ui-monospace, Consolas, monospace; font-size: 0.75rem; color: var(--muted); padding: 4px 8px; background: #0a111a; border-radius: 6px; border: 1px solid var(--border); }
  .opacity-wrap {
    display: none; align-items: center; gap: 6px; padding: 4px 9px;
    background: #0a111a; border: 1px solid var(--border); border-radius: 8px;
    font-size: 0.74rem; color: var(--muted); font-weight: 600;
  }
  .opacity-wrap input[type="range"] { width: 82px; accent-color: var(--accent); cursor: pointer; }

  /* Main Layout */
  .layout { flex: 1; display: grid; grid-template-columns: 1fr 370px; min-height: 0; position: relative; }
  @media (max-width: 960px) {
    .layout { grid-template-columns: 1fr; grid-template-rows: 1fr 44%; }
  }

  /* Viewport (Map + Radar Canvas) */
  .viewport { position: relative; background: #060a10; overflow: hidden; user-select: none; touch-action: none; }
  #mainCanvas { width: 100%; height: 100%; display: block; cursor: grab; }
  #mainCanvas.dragging { cursor: grabbing; }

  .hud-controls {
    position: absolute; top: 12px; left: 12px; display: flex; flex-direction: column; gap: 6px; z-index: 10;
  }
  .hud-btn {
    width: 34px; height: 34px; border-radius: 8px; border: 1px solid var(--border);
    background: rgba(15, 23, 35, 0.88); color: var(--text); font-size: 1rem; font-weight: 700;
    cursor: pointer; display: flex; align-items: center; justify-content: center;
    backdrop-filter: blur(4px);
  }
  .hud-btn:hover { border-color: var(--accent); color: var(--accent); }

  .hud-legend {
    position: absolute; bottom: 12px; left: 12px;
    background: rgba(15, 23, 35, 0.86); border: 1px solid var(--border); border-radius: 8px;
    padding: 6px 10px; font-size: 0.7rem; color: var(--muted); display: flex; gap: 10px; flex-wrap: wrap;
    backdrop-filter: blur(4px); pointer-events: none;
  }
  .hud-legend span { display: inline-flex; align-items: center; gap: 4px; }
  .sw { width: 8px; height: 8px; border-radius: 50%; display: inline-block; }

  /* Right Sidebar */
  aside {
    background: var(--panel); border-left: 1px solid var(--border);
    display: flex; flex-direction: column; min-height: 0; overflow: hidden;
  }

  /* Selected Aircraft Details Panel */
  .detail-panel {
    border-bottom: 1px solid var(--border); background: #0c131e;
    max-height: 60%; overflow-y: auto; display: none; flex-shrink: 0;
  }
  .detail-panel.open { display: block; }
  .detail-photo-wrap { position: relative; width: 100%; height: 148px; background: #070b11; overflow: hidden; }
  .detail-photo { width: 100%; height: 100%; object-fit: cover; display: block; }
  .detail-photo-fallback {
    width: 100%; height: 100%; display: flex; align-items: center; justify-content: center;
    color: var(--muted); font-size: 0.8rem; background: linear-gradient(135deg, #0d1624, #09101a);
  }
  .detail-close {
    position: absolute; top: 8px; right: 8px; width: 28px; height: 28px; border-radius: 50%;
    border: 1px solid rgba(255,255,255,0.2); background: rgba(8,13,20,0.8); color: #fff;
    cursor: pointer; font-weight: 700;
  }
  .detail-body { padding: 12px 14px; display: flex; flex-direction: column; gap: 10px; }
  .flight-head { display: flex; align-items: baseline; justify-content: space-between; gap: 8px; flex-wrap: wrap; }
  .flight-ids { display: flex; align-items: center; gap: 7px; flex-wrap: wrap; }
  .cs-main { font-size: 1.25rem; font-weight: 800; color: #fff; letter-spacing: 0.03em; }
  .badge-comm {
    background: rgba(56,189,248,0.18); border: 1px solid var(--accent); color: var(--accent);
    font-size: 0.76rem; font-weight: 700; padding: 2px 7px; border-radius: 6px;
  }
  .badge-emg {
    background: rgba(248,113,113,0.2); border: 1px solid var(--danger); color: var(--danger);
    font-size: 0.74rem; font-weight: 800; padding: 2px 7px; border-radius: 6px;
  }
  .airline-sub { font-size: 0.8rem; color: var(--muted); }

  /* Route Card */
  .route-card {
    background: var(--card); border: 1px solid var(--border); border-radius: 10px; padding: 10px 12px;
  }
  .route-row { display: flex; align-items: center; justify-content: space-between; gap: 8px; }
  .apt { display: flex; flex-direction: column; max-width: 42%; }
  .apt.right { text-align: right; align-items: flex-end; }
  .apt-code { font-size: 1.15rem; font-weight: 800; color: #fff; letter-spacing: 0.04em; }
  .apt-city { font-size: 0.72rem; color: var(--muted); white-space: nowrap; overflow: hidden; text-overflow: ellipsis; max-width: 128px; }
  .route-mid { flex: 1; display: flex; flex-direction: column; align-items: center; gap: 3px; }
  .route-bar-bg { width: 100%; height: 4px; background: #233349; border-radius: 4px; overflow: hidden; }
  .route-bar-fill { height: 100%; background: linear-gradient(90deg, var(--emerald), var(--accent)); width: 0%; transition: width 0.3s; }
  .route-dist { font-family: ui-monospace, Consolas, monospace; font-size: 0.68rem; color: var(--accent); }

  /* Telemetry Grid */
  .telem-grid { display: grid; grid-template-columns: repeat(3, 1fr); gap: 6px; }
  .t-cell { background: var(--card); border: 1px solid rgba(35,51,73,0.7); border-radius: 8px; padding: 6px 8px; }
  .t-lbl { font-size: 0.64rem; color: var(--muted); text-transform: uppercase; letter-spacing: 0.05em; }
  .t-val { font-family: ui-monospace, Consolas, monospace; font-size: 0.84rem; font-weight: 700; color: #fff; margin-top: 2px; white-space: nowrap; overflow: hidden; text-overflow: ellipsis; }

  /* Aircraft List */
  .list-head {
    display: flex; justify-content: space-between; align-items: center;
    padding: 8px 12px; font-size: 0.74rem; font-weight: 700; color: var(--muted);
    text-transform: uppercase; letter-spacing: 0.05em; border-bottom: 1px solid var(--border);
  }
  .ac-list { flex: 1; overflow-y: auto; }
  .ac-row {
    display: grid; grid-template-columns: 1.25fr 0.85fr 0.75fr 0.7fr;
    gap: 6px; padding: 8px 12px; border-bottom: 1px solid rgba(35,51,73,0.45);
    cursor: pointer; font-size: 0.78rem; align-items: center;
  }
  .ac-row:hover { background: rgba(56,189,248,0.08); }
  .ac-row.selected { background: rgba(56,189,248,0.18); border-left: 3px solid var(--accent); }
  .ac-cs { font-weight: 700; color: #fff; white-space: nowrap; overflow: hidden; text-overflow: ellipsis; }
  .ac-sub { font-size: 0.68rem; color: var(--muted); }
  .mono { font-family: ui-monospace, Consolas, monospace; }

  /* Settings Modal */
  .modal-bg {
    position: fixed; inset: 0; background: rgba(4,8,14,0.75); display: none;
    align-items: center; justify-content: center; z-index: 50; padding: 16px;
  }
  .modal-bg.open { display: flex; }
  .modal {
    width: 100%; max-width: 390px; background: var(--panel); border: 1px solid var(--border);
    border-radius: 14px; padding: 18px; display: flex; flex-direction: column; gap: 12px;
  }
  .modal h2 { font-size: 1rem; color: var(--accent); }
  .field label { display: block; font-size: 0.75rem; color: var(--muted); margin-bottom: 4px; }
  .field input { width: 100%; padding: 8px 10px; border-radius: 8px; border: 1px solid var(--border); background: #09101a; color: #fff; font-size: 0.85rem; }
  .row2 { display: grid; grid-template-columns: 1fr 1fr; gap: 8px; }
</style>
</head>
<body>
<header>
  <div class="brand">
    <span class="dot" id="statusDot"></span>
    <span>ADS-B AIRCRAFT TRACKER</span>
    <span class="meta-pill" id="statsPill">Connecting...</span>
  </div>
  <div class="bar-group">
    <button class="btn active" id="btnMapView">Map View</button>
    <button class="btn" id="btnRadarView">Radar View</button>
    <span id="layerGroup" style="display:inline-flex;gap:4px;">
      <button class="btn active" id="btnLayerDark">Dark</button>
      <button class="btn" id="btnLayerGmaps">Google Maps</button>
      <button class="btn" id="btnLayerGhyb">Google Hybrid</button>
      <button class="btn" id="btnLayerSat">Satellite</button>
    </span>
    <button class="btn active" id="btnAirports" title="Toggle Airport & Runway ILS Overlays">Airports</button>
    <span class="opacity-wrap" id="radarOpacityWrap" title="Radar Map Overlay Transparency">
      <span>Map</span>
      <input type="range" id="radarOpacitySlider" min="0" max="100" value="40" />
      <span id="radarOpacityVal" class="mono" style="color:var(--accent);min-width:30px;">40%</span>
    </span>
    <select class="filter-select" id="typeFilter" title="Filter Aircraft Type">
      <option value="all">All Aircraft</option>
      <option value="commercial">Commercial</option>
      <option value="military">Military</option>
      <option value="light">Light Aircraft</option>
      <option value="helicopter">Helicopters</option>
      <option value="glider">Gliders</option>
      <option value="microlight">Microlights</option>
    </select>
    <input class="search-input" id="searchBox" type="text" placeholder="Search callsign, flight, reg..." />
    <button class="btn" id="btnSettings">&#9881; Location</button>
    <a class="btn" href="/setup">Wi-Fi</a>
    <button class="btn" id="btnAbout">About</button>
  </div>
</header>

<div class="layout">
  <div class="viewport" id="viewport">
    <canvas id="mainCanvas"></canvas>
    <div class="hud-controls">
      <button class="hud-btn" id="btnZoomIn" title="Zoom In">+</button>
      <button class="hud-btn" id="btnZoomOut" title="Zoom Out">&minus;</button>
      <button class="hud-btn" id="btnCenterHome" title="Center on Home">&#8982;</button>
    </div>
    <div class="hud-legend">
      <span><i class="sw" style="background:#fbbf24"></i> &lt;5k ft</span>
      <span><i class="sw" style="background:#34d399"></i> 5k-20k ft</span>
      <span><i class="sw" style="background:#38bdf8"></i> 20k-35k ft</span>
      <span><i class="sw" style="background:#a78bfa"></i> &gt;35k ft</span>
      <span><i class="sw" style="background:#f87171"></i> Emergency</span>
    </div>
  </div>

  <aside>
    <div class="detail-panel" id="detailPanel">
      <div class="detail-photo-wrap" id="photoWrap">
        <div class="detail-photo-fallback" id="photoFallback">No Aircraft Photo</div>
        <img class="detail-photo" id="acPhoto" style="display:none;" alt="Aircraft" />
        <button class="detail-close" id="btnCloseDetail" title="Close">&times;</button>
      </div>
      <div class="detail-body">
        <div class="flight-head">
          <div>
            <div class="flight-ids">
              <span class="cs-main" id="dCallsign">---</span>
              <span class="badge-comm" id="dCommId" style="display:none;"></span>
              <span class="badge-emg" id="dEmg" style="display:none;"></span>
            </div>
            <div class="airline-sub" id="dAirline">Loading aircraft details...</div>
          </div>
          <button class="btn" id="btnFollow">Follow</button>
        </div>

        <div class="route-card" id="routeCard">
          <div class="route-row">
            <div class="apt">
              <span class="apt-code" id="dOrigCode">---</span>
              <span class="apt-city" id="dOrigCity">Origin unknown</span>
            </div>
            <div class="route-mid">
              <span style="font-size:0.85rem;color:var(--accent);">&#9992;</span>
              <div class="route-bar-bg"><div class="route-bar-fill" id="dRouteBar"></div></div>
              <span class="route-dist" id="dRoutePct">--</span>
            </div>
            <div class="apt right">
              <span class="apt-code" id="dDestCode">---</span>
              <span class="apt-city" id="dDestCity">Destination unknown</span>
            </div>
          </div>
        </div>

        <div class="telem-grid">
          <div class="t-cell"><div class="t-lbl">Altitude</div><div class="t-val" id="dAlt">--</div></div>
          <div class="t-cell"><div class="t-lbl">Vert Rate</div><div class="t-val" id="dVrate">--</div></div>
          <div class="t-cell"><div class="t-lbl">Speed</div><div class="t-val" id="dSpd">--</div></div>
          <div class="t-cell"><div class="t-lbl">Track</div><div class="t-val" id="dTrk">--</div></div>
          <div class="t-cell"><div class="t-lbl">Squawk</div><div class="t-val" id="dSqk">--</div></div>
          <div class="t-cell"><div class="t-lbl">Range / Brg</div><div class="t-val" id="dDist">--</div></div>
          <div class="t-cell"><div class="t-lbl">Registration</div><div class="t-val" id="dReg">--</div></div>
          <div class="t-cell"><div class="t-lbl">Type / Model</div><div class="t-val" id="dType">--</div></div>
          <div class="t-cell"><div class="t-lbl">ICAO24 Hex</div><div class="t-val" id="dHex">--</div></div>
        </div>
      </div>
    </div>

    <div class="list-head">
      <span>Live Aircraft</span>
      <span id="listCount">0 tracked</span>
    </div>
    <div class="ac-list" id="acList"></div>
  </aside>
</div>

<!-- Location & Range Settings Modal -->
<div class="modal-bg" id="settingsModal">
  <div class="modal">
    <h2>Observer Location &amp; Range</h2>
    <div class="field"><label>Station Name</label><input id="cfgName" type="text" /></div>
    <div class="row2">
      <div class="field"><label>Latitude</label><input id="cfgLat" type="number" step="0.0001" /></div>
      <div class="field"><label>Longitude</label><input id="cfgLon" type="number" step="0.0001" /></div>
    </div>
    <div class="field"><label>Coverage Radius (NM, 10 - 250)</label><input id="cfgRad" type="number" min="10" max="250" /></div>
    <div style="display:flex;gap:6px;margin-top:4px;flex-wrap:wrap;">
      <button class="btn" id="btnAutoLoc" style="flex:1;justify-content:center;">Auto-Detect</button>
      <button class="btn" id="btnPickHome" style="flex:1;justify-content:center;">Pick on Map</button>
    </div>
    <div style="display:flex;gap:8px;">
      <button class="btn active" id="btnSaveCfg" style="flex:1;justify-content:center;">Save Home</button>
      <button class="btn" id="btnCancelCfg">Cancel</button>
    </div>
  </div>
</div>

<!-- About Modal -->
<div class="modal-bg" id="aboutModal">
  <div class="modal" style="max-width:430px;">
    <div style="display:flex;justify-content:space-between;align-items:center;">
      <h2>About ESP32 ADS-B Tracker</h2>
      <span class="meta-pill" id="aboutVer">v1.2.0</span>
    </div>
    <p style="font-size:0.82rem;color:var(--muted);line-height:1.5;">
      Self-contained ESP32 ADS-B aircraft tracker featuring a live interactive Map View, 60 FPS Polar ATC Radar View with circular map overlay, airport &amp; ILS runway overlays, commercial flight IDs, live Origin &rarr; Destination routes, HD photos, and full flight breadcrumb trails.
    </p>
    <div class="telem-grid" style="grid-template-columns:repeat(2,1fr);">
      <div class="t-cell"><div class="t-lbl">Hardware</div><div class="t-val" id="aboutChip">ESP32</div></div>
      <div class="t-cell"><div class="t-lbl">Wi-Fi / RSSI</div><div class="t-val" id="aboutWifi">--</div></div>
      <div class="t-cell"><div class="t-lbl">Free / Min Heap</div><div class="t-val" id="aboutHeap">--</div></div>
      <div class="t-cell"><div class="t-lbl">Uptime</div><div class="t-val" id="aboutUptime">--</div></div>
    </div>
    <p style="font-size:0.74rem;color:var(--muted);line-height:1.45;">
      <b>Live Feeds:</b> adsb.lol, airplanes.live, adsb.fi, hexdb.io, adsbdb.com, OpenSky Network &amp; Planespotters.net.
    </p>
    <div style="border-top:1px solid var(--border);padding-top:10px;display:flex;justify-content:space-between;align-items:center;gap:8px;">
      <span style="font-size:0.78rem;color:var(--text);font-weight:600;">Copyright &copy; 2026 A N Newman</span>
      <button class="btn active" id="btnCloseAbout">Close</button>
    </div>
  </div>
</div>

<script>
const canvas = document.getElementById('mainCanvas');
const ctx = canvas.getContext('2d');
const viewport = document.getElementById('viewport');

let cfg = { lat: 51.4700, lon: -0.4543, radius: 80, name: 'HOME BASE' };
let viewMode = 'map'; // 'map' or 'radar'
let mapLayer = 'dark'; // 'dark', 'gmaps', 'ghyb', 'sat'
let mapLat = 51.4700, mapLon = -0.4543, mapZoom = 9;
let targetMapLat = 51.4700, targetMapLon = -0.4543, targetMapZoom = 9;
let radarLat = 51.4700, radarLon = -0.4543;
let useCameraEase = false;
let radarMapOpacity = Number(localStorage.getItem('adsb_radar_opacity') ?? 40) / 100;
let typeFilter = 'all';
let showAirports = true;
let autoExpandActive = false;
let pickingHomeOnMap = false;
let sweepAngle = 0;

const RADAR_STEPS = [2, 3, 5, 8, 12, 15, 25, 40, 60, 80, 120, 160, 200, 250];
const AIRPORTS = [
  ['BHX','Birmingham',52.4539,-1.7480,150],
  ['CVT','Coventry',52.3697,-1.4797,50],
  ['EMA','East Midlands',52.8311,-1.3281,90],
  ['MAN','Manchester',53.3537,-2.2750,53],
  ['LPL','Liverpool',53.3336,-2.8497,90],
  ['LHR','Heathrow',51.4700,-0.4543,90],
  ['LGW','Gatwick',51.1537,-0.1821,79],
  ['STN','Stansted',51.8850,0.2350,42],
  ['LTN','Luton',51.8747,-0.3683,75],
  ['LCY','London City',51.5053,0.0553,93],
  ['SEN','Southend',51.5714,0.6956,54],
  ['BRS','Bristol',51.3827,-2.7191,90],
  ['CWL','Cardiff',51.3967,-3.3433,118],
  ['SOU','Southampton',50.9503,-1.3568,20],
  ['BOH','Bournemouth',50.7800,-1.8425,77],
  ['EXT','Exeter',50.7344,-3.4139,80],
  ['LBA','Leeds Bradford',53.8659,-1.6606,141],
  ['NCL','Newcastle',55.0375,-1.6917,67],
  ['MME','Teesside',54.5092,-1.4294,48],
  ['HUY','Humberside',53.5744,-0.3508,21],
  ['NWI','Norwich',52.6758,1.2828,90],
  ['EDI','Edinburgh',55.9500,-3.3725,61],
  ['GLA','Glasgow',55.8719,-4.4331,49],
  ['ABZ','Aberdeen',57.2019,-2.1978,162],
  ['INV','Inverness',57.5425,-4.0475,51],
  ['BFS','Belfast Intl',54.6575,-6.2158,69],
  ['BHD','Belfast City',54.6181,-5.8725,37],
  ['DUB','Dublin',53.4213,-6.2701,98],
  ['ORK','Cork',51.8413,-8.4911,163],
  ['SNN','Shannon',52.7020,-8.9248,59],
  ['OXF','Oxford',51.8369,-1.3200,11],
  ['GLO','Gloucester',51.8942,-2.1672,90],
  ['FAB','Farnborough',51.2758,-0.7763,62],
  ['BZZ','RAF Brize Norton',51.7500,-1.5836,75],
  ['LKZ','RAF Lakenheath',52.4093,0.5610,57],
  ['MHZ','RAF Mildenhall',52.3619,0.4864,106],
  ['QCY','RAF Coningsby',53.0930,-0.1660,71],
  ['WTN','RAF Waddington',53.1662,-0.5238,22],
  ['AMS','Amsterdam',52.3086,4.7639,183],
  ['CDG','Paris CDG',49.0097,2.5479,86],
  ['BRU','Brussels',50.9014,4.4844,68],
  ['FRA','Frankfurt',50.0379,8.5622,68],
  ['BSL','Basel',47.5900,7.5292,155]
];

function drawAirportsOverlay(projectFn, nmToPx, showIls) {
  if (!showAirports) return;
  const rwyHalfNm = 0.95;
  const ilsNm = 6.0;
  for (const [code, name, lat, lon, hdg] of AIRPORTS) {
    const c = projectFn(lat, lon);
    if (!c || c.x < -60 || c.x > canvas.width + 60 || c.y < -60 || c.y > canvas.height + 60) continue;

    const rad = (hdg - 90) * DEG;
    const dx = Math.cos(rad), dy = Math.sin(rad);
    const rwyLen = Math.max(9, rwyHalfNm * nmToPx);

    // Extended dashed ILS localizer centerlines (when zoomed in enough)
    if (showIls && nmToPx >= 4.5) {
      const ilsLen = Math.max(rwyLen + 12, ilsNm * nmToPx);
      ctx.save();
      ctx.strokeStyle = 'rgba(0, 255, 204, 0.34)';
      ctx.lineWidth = 1.2;
      ctx.setLineDash([5, 5]);
      ctx.beginPath();
      ctx.moveTo(c.x - dx * ilsLen, c.y - dy * ilsLen);
      ctx.lineTo(c.x + dx * ilsLen, c.y + dy * ilsLen);
      ctx.stroke();
      ctx.restore();
    }

    // Physical runway strip (teal glow + crisp white core)
    ctx.save();
    ctx.lineCap = 'round';
    ctx.strokeStyle = 'rgba(0, 255, 204, 0.85)';
    ctx.lineWidth = 5;
    ctx.beginPath();
    ctx.moveTo(c.x - dx * rwyLen, c.y - dy * rwyLen);
    ctx.lineTo(c.x + dx * rwyLen, c.y + dy * rwyLen);
    ctx.stroke();
    ctx.strokeStyle = '#ffffff';
    ctx.lineWidth = 1.8;
    ctx.stroke();

    // High-contrast airport code badge
    ctx.font = 'bold 10px ui-monospace, Consolas, monospace';
    const tw = ctx.measureText(code).width;
    const bx = c.x - tw / 2 - 4, by = c.y - 20;
    ctx.fillStyle = 'rgba(6, 12, 20, 0.86)';
    ctx.fillRect(bx, by, tw + 8, 14);
    ctx.strokeStyle = 'rgba(0, 255, 204, 0.8)';
    ctx.lineWidth = 1;
    ctx.strokeRect(bx, by, tw + 8, 14);
    ctx.fillStyle = '#5eead4';
    ctx.fillText(code, bx + 4, by + 10.5);
    ctx.restore();
  }
}

let aircraftMap = new Map(); // icao -> aircraft obj
let metaCache = new Map();   // icao -> { aircraft, route }
let photoCache = new Map();  // icao -> { url, credit } | null
let traceCache = new Map();  // icao -> [[lat, lon, alt], ...]
let liveTrails = new Map();  // icao -> [[lat, lon, alt], ...]
let selectedIcao = null;
let followSelected = false;
let searchFilter = '';

const tileCache = new Map();
let isDragging = false, dragStartX = 0, dragStartY = 0, dragMoved = false;
let screenTargets = [];

// ---- Geometry & Math Helpers ----
const DEG = Math.PI / 180;
function haversineNm(lat1, lon1, lat2, lon2) {
  const R = 3440.065;
  const dLat = (lat2 - lat1) * DEG, dLon = (lon2 - lon1) * DEG;
  const a = Math.sin(dLat/2)**2 + Math.cos(lat1*DEG)*Math.cos(lat2*DEG)*Math.sin(dLon/2)**2;
  return R * 2 * Math.atan2(Math.sqrt(a), Math.sqrt(1 - a));
}
function bearingDeg(lat1, lon1, lat2, lon2) {
  const y = Math.sin((lon2-lon1)*DEG) * Math.cos(lat2*DEG);
  const x = Math.cos(lat1*DEG)*Math.sin(lat2*DEG) - Math.sin(lat1*DEG)*Math.cos(lat2*DEG)*Math.cos((lon2-lon1)*DEG);
  return (Math.atan2(y, x) / DEG + 360) % 360;
}
function altColor(alt, sqk) {
  if (sqk === '7700' || sqk === '7600' || sqk === '7500') return '#f87171';
  if (alt === 'ground' || alt <= 0) return '#94a3b8';
  if (alt < 5000) return '#fbbf24';
  if (alt < 20000) return '#34d399';
  if (alt < 35000) return '#38bdf8';
  return '#a78bfa';
}
function esc(s) {
  return String(s ?? '').replace(/[&<>"']/g, c => ({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));
}

// Web Mercator projection
function latLonToWorld(lat, lon, z) {
  const scale = 256 * Math.pow(2, z);
  const x = (lon + 180) / 360 * scale;
  const s = Math.sin(Math.max(-85, Math.min(85, lat)) * DEG);
  const y = (0.5 - Math.log((1 + s) / (1 - s)) / (4 * Math.PI)) * scale;
  return { x, y };
}
function worldToLatLon(x, y, z) {
  const scale = 256 * Math.pow(2, z);
  const lon = x / scale * 360 - 180;
  const n = Math.PI - 2 * Math.PI * y / scale;
  const lat = (180 / Math.PI) * Math.atan(0.5 * (Math.exp(n) - Math.exp(-n)));
  return { lat, lon };
}
function latLonToScreen(lat, lon) {
  const c = latLonToWorld(mapLat, mapLon, mapZoom);
  const p = latLonToWorld(lat, lon, mapZoom);
  return { x: canvas.width / 2 + (p.x - c.x), y: canvas.height / 2 + (p.y - c.y) };
}
function greatCirclePoints(lat1, lon1, lat2, lon2, steps = 48) {
  const f1 = lat1*DEG, l1 = lon1*DEG, f2 = lat2*DEG, l2 = lon2*DEG;
  const d = 2 * Math.asin(Math.sqrt(Math.sin((f2-f1)/2)**2 + Math.cos(f1)*Math.cos(f2)*Math.sin((l2-l1)/2)**2));
  if (d < 0.0001) return [[lat1, lon1], [lat2, lon2]];
  const pts = [];
  for (let i = 0; i <= steps; i++) {
    const t = i / steps;
    const A = Math.sin((1-t)*d) / Math.sin(d), B = Math.sin(t*d) / Math.sin(d);
    const x = A*Math.cos(f1)*Math.cos(l1) + B*Math.cos(f2)*Math.cos(l2);
    const y = A*Math.cos(f1)*Math.sin(l1) + B*Math.cos(f2)*Math.sin(l2);
    const z = A*Math.sin(f1) + B*Math.sin(f2);
    pts.push([Math.atan2(z, Math.sqrt(x*x+y*y))/DEG, Math.atan2(y, x)/DEG]);
  }
  return pts;
}

// ---- Tile Loader ----
function getTile(z, x, y) {
  const maxT = Math.pow(2, z);
  const wx = ((x % maxT) + maxT) % maxT;
  if (y < 0 || y >= maxT) return null;
  const key = `${mapLayer}/${z}/${wx}/${y}`;
  if (tileCache.has(key)) return tileCache.get(key);
  const img = new Image();
  const s = (wx + y) & 3;
  if (mapLayer === 'gmaps') {
    img.src = `https://mt${s}.google.com/vt/lyrs=m&x=${wx}&y=${y}&z=${z}`;
  } else if (mapLayer === 'ghyb') {
    img.src = `https://mt${s}.google.com/vt/lyrs=y&x=${wx}&y=${y}&z=${z}`;
  } else if (mapLayer === 'sat') {
    img.crossOrigin = 'anonymous';
    img.src = `https://server.arcgisonline.com/ArcGIS/rest/services/World_Imagery/MapServer/tile/${z}/${y}/${wx}`;
  } else {
    img.crossOrigin = 'anonymous';
    img.src = `https://tile.openstreetmap.org/${z}/${wx}/${y}.png`;
  }
  const rec = { img, ok: false };
  img.onload = () => { rec.ok = true; };
  if (tileCache.size > 400) {
    const first = tileCache.keys().next().value;
    tileCache.delete(first);
  }
  tileCache.set(key, rec);
  return rec;
}

// ---- Draw Oriented Aircraft Silhouette ----
function drawPlaneIcon(x, y, trackDeg, color, isSelected, isHeli) {
  ctx.save();
  ctx.translate(x, y);
  ctx.rotate((trackDeg || 0) * DEG);
  const s = isSelected ? 1.3 : 1.0;
  ctx.scale(s, s);
  ctx.fillStyle = color;
  ctx.strokeStyle = isSelected ? '#ffffff' : 'rgba(6,10,16,0.9)';
  ctx.lineWidth = isSelected ? 1.6 : 1.1;

  if (isHeli) {
    // Top-down helicopter fuselage (teardrop cabin + tail boom + tail fin)
    ctx.beginPath();
    ctx.ellipse(0, -2.5, 3.2, 5.2, 0, 0, Math.PI * 2);
    ctx.fill();
    ctx.stroke();

    // Tail boom & tail rotor stabilizer
    ctx.strokeStyle = color;
    ctx.lineWidth = 2.1;
    ctx.beginPath();
    ctx.moveTo(0, 2.5); ctx.lineTo(0, 10.5);
    ctx.moveTo(-3.2, 9.2); ctx.lineTo(3.2, 9.2);
    ctx.stroke();

    // Spinning 4-blade main rotor
    const rotorAng = (Date.now() * 0.012) % (Math.PI * 2);
    ctx.save();
    ctx.translate(0, -2.2);
    ctx.rotate(rotorAng);
    ctx.strokeStyle = isSelected ? '#ffffff' : 'rgba(255,255,255,0.85)';
    ctx.lineWidth = 1.4;
    ctx.beginPath();
    ctx.moveTo(-9.5, 0); ctx.lineTo(9.5, 0);
    ctx.moveTo(0, -9.5); ctx.lineTo(0, 9.5);
    ctx.stroke();
    ctx.restore();
    ctx.restore();
  } else {
    ctx.beginPath();
    ctx.moveTo(0, -10);
    ctx.lineTo(2, -3);
    ctx.lineTo(10, 2);
    ctx.lineTo(10, 4.5);
    ctx.lineTo(2, 2.2);
    ctx.lineTo(1.6, 7);
    ctx.lineTo(5, 9.5);
    ctx.lineTo(5, 11);
    ctx.lineTo(0, 9.5);
    ctx.lineTo(-5, 11);
    ctx.lineTo(-5, 9.5);
    ctx.lineTo(-1.6, 7);
    ctx.lineTo(-2, 2.2);
    ctx.lineTo(-10, 4.5);
    ctx.lineTo(-10, 2);
    ctx.lineTo(-2, -3);
    ctx.closePath();
    ctx.fill();
    ctx.stroke();
    ctx.restore();
  }

  if (isSelected) {
    ctx.save();
    ctx.strokeStyle = '#ffffff';
    ctx.lineWidth = 1.6;
    ctx.setLineDash([4, 3]);
    ctx.beginPath();
    ctx.arc(x, y, 18, 0, Math.PI * 2);
    ctx.stroke();
    ctx.restore();
  }
}

function classifyAircraft(cat, type, cs, dbFlags) {
  const c = String(cat || '').toUpperCase();
  const t = String(type || '').toUpperCase();
  const f = String(cs || '').toUpperCase();
  const isMilFlag = ((Number(dbFlags || 0) & 1) !== 0);
  const isMilPattern = /^(EUFI|F15|F16|F18|F22|F35|HAWK|A400|C130|C30J|C17|K35R|K35E|KC10|KC46|E3|R135|P8|B52|B1|B2|TORN|TEX2|V22|H64|UH60|CH47|MRTT|T38|M346|MIR2|RFAL|GRIP|CN35|C295|C27J|E6|E8|U2|RQ4)/.test(t) ||
    /^(RRR|RFR|ASCOT|NATO|RCH|CNV|LAGR|QID|SHF|AAC|NAVY|RAF|GAF|FAF|IAM|MMF|USAF|CFC|ASY|BAF|NAF|DAF|PLF|HAF|AME)/.test(f);
  if (isMilFlag || isMilPattern) {
    return 'military';
  }
  if (c === 'A7' || /^(R22|R44|R66|EC\d|H1\d|H2\d|H4\d|H5\d|H6\d|AS3|AS5|AW1|A109|A139|A169|A189|B06|B212|B407|B412|B429|B505|S76|S92|BK17|MD52|EXPL|G2CA|H500|UH1|CH47|NH90|PUMA|LYNX|WASP|GAZL)/.test(t)) {
    return 'helicopter';
  }
  if (c === 'B1' || /^(GLID|ASW|LS[1-9]|DG\d|DISC|VENT|ASK|SZD|DUOD|ARCU|JS\d|LIBE|PW5|NIMB|JANU|PIK2)/.test(t)) {
    return 'glider';
  }
  if (c === 'B4' || /^(ULAC|GYRO|MXL|IKAR|C42|EV97|CTLS|FK9|TL20|SAVA|SKY|EFOX|P92|P202|VL3|WT9|A22|A32|MT03|MTO|CAVO|AUTO|QUIC|CTSW|FDCT|CH7|SIRA|NG4|BREE|COY2|FOX|T600|PION)/.test(t)) {
    return 'microlight';
  }
  if (c === 'A3' || c === 'A4' || c === 'A5' || /^(A20N|A21N|A30|A31|A32|A33|A34|A35|A38|B38M|B39M|B71|B72|B73|B74|B75|B76|B77|B78|BCS|CRJ|E17|E19|E29|E135|E145|DH8|AT4|AT7|F70|F100|MD8|MD9|B46|RJ85|RJ1H|SU95|C919)/.test(t)) {
    return 'commercial';
  }
  if (c === 'A1' || c === 'A2' || /^(C15|C17|C18|C20|C21|PA18|PA24|PA28|PA30|PA31|PA32|PA34|PA38|PA44|PA46|P28|DA20|DA40|DA42|DA62|SR20|SR22|DR40|BE3|BE5|BE7|BE9|M20|RV\d|TB\d|AA5|PC12|TBM|SF25|SLG|P06T|GA7|TOBA|DV20|P208|P210|C310|C340|C402|C414|C421|BN2|DHC2|DHC6|G115|PUP|CHIP|TAMP|ROBN|JODL|CAP1|Y18T|PIPR)/.test(t)) {
    return 'light';
  }
  // Heuristic fallback: 3-letter airline ICAO callsign prefix + digits -> commercial
  if (/^[A-Z]{3}\d/.test(cs)) return 'commercial';
  return 'light';
}

function matchesFilter(ac) {
  if (typeFilter === 'all') return true;
  if (ac.hex === selectedIcao) return true;
  return ac.kind === typeFilter;
}

// Smooth dead-reckoning position between ADS-B polls (with 600ms fix-blend to avoid jumps)
function getVisualPos(ac, nowMs) {
  let lat = ac.lat, lon = ac.lon;
  if (ac.alt !== 'ground' && ac.spd && ac.spd >= 25) {
    const dt = Math.max(0, Math.min(7.5, (nowMs - (ac.ts || nowMs)) / 1000));
    if (dt > 0.01) {
      const distNm = (ac.spd / 3600) * dt;
      const rad = (ac.track || 0) * DEG;
      const dLat = (distNm * Math.cos(rad)) / 60.0;
      const cosLat = Math.max(0.15, Math.cos(ac.lat * DEG));
      const dLon = (distNm * Math.sin(rad)) / (60.0 * cosLat);
      lat += dLat;
      lon += dLon;
    }
  }
  if (ac.prevVisLat != null && ac.ts) {
    const blend = Math.max(0, Math.min(1, (nowMs - ac.ts) / 600));
    if (blend < 1) {
      lat = ac.prevVisLat + (lat - ac.prevVisLat) * blend;
      lon = ac.prevVisLon + (lon - ac.prevVisLon) * blend;
    }
  }
  return { lat, lon };
}

function getZoomMaxPlanes(z) {
  if (z <= 6) return 18;
  if (z <= 7) return 30;
  if (z <= 8) return 45;
  if (z <= 9) return 70;
  return 999;
}

function getBestRoute(meta) {
  if (!meta) return null;
  const hr = meta.hexroute;
  if (hr && hr.origin && hr.destination && hr.origin.latitude != null && hr.destination.latitude != null) {
    return {
      origin: {
        code: hr.origin.iata || hr.origin.icao || '---',
        city: hr.origin.region_name || hr.origin.airport || '',
        lat: Number(hr.origin.latitude),
        lon: Number(hr.origin.longitude)
      },
      destination: {
        code: hr.destination.iata || hr.destination.icao || '---',
        city: hr.destination.region_name || hr.destination.airport || '',
        lat: Number(hr.destination.latitude),
        lon: Number(hr.destination.longitude)
      }
    };
  }
  const rt = meta.route && meta.route.response && meta.route.response.flightroute;
  if (rt && rt.origin && rt.destination) {
    return {
      origin: {
        code: rt.origin.iata_code || rt.origin.icao_code || '---',
        city: rt.origin.municipality || rt.origin.name || '',
        lat: rt.origin.latitude != null ? Number(rt.origin.latitude) : null,
        lon: rt.origin.longitude != null ? Number(rt.origin.longitude) : null
      },
      destination: {
        code: rt.destination.iata_code || rt.destination.icao_code || '---',
        city: rt.destination.municipality || rt.destination.name || '',
        lat: rt.destination.latitude != null ? Number(rt.destination.latitude) : null,
        lon: rt.destination.longitude != null ? Number(rt.destination.longitude) : null
      }
    };
  }
  return null;
}

function formatAltTag(ac) {
  if (ac.alt === 'ground') return 'GND';
  const v = ac.vrate > 250 ? ' ▲' : ac.vrate < -250 ? ' ▼' : '';
  return `${Math.round(ac.alt).toLocaleString()}ft${v}`;
}

function drawAircraftTag(x, y, ac, color, isSel) {
  const line1 = ac.label;
  const line2 = formatAltTag(ac);
  ctx.font = isSel ? 'bold 11px ui-monospace, Consolas, monospace' : 'bold 10px ui-monospace, Consolas, monospace';
  const w1 = ctx.measureText(line1).width;
  ctx.font = '10px ui-monospace, Consolas, monospace';
  const w2 = ctx.measureText(line2).width;
  const bw = Math.max(w1, w2) + 8;
  const bh = 25;
  const bx = x + 12, by = y - 12;

  ctx.fillStyle = isSel ? 'rgba(15,23,35,0.92)' : 'rgba(8,13,20,0.78)';
  ctx.fillRect(bx, by, bw, bh);
  if (isSel) {
    ctx.strokeStyle = 'rgba(255,255,255,0.65)';
    ctx.lineWidth = 1;
    ctx.strokeRect(bx, by, bw, bh);
  }
  ctx.font = isSel ? 'bold 11px ui-monospace, Consolas, monospace' : 'bold 10px ui-monospace, Consolas, monospace';
  ctx.fillStyle = '#ffffff';
  ctx.fillText(line1, bx + 4, by + 10);
  ctx.font = '10px ui-monospace, Consolas, monospace';
  ctx.fillStyle = color;
  ctx.fillText(line2, bx + 4, by + 21);
}

// ---- Render Map View ----
function renderMap() {
  const w = canvas.width, h = canvas.height;
  const nowMs = Date.now();
  ctx.fillStyle = '#080e17';
  ctx.fillRect(0, 0, w, h);

  // 1. Tiles
  const z = Math.round(mapZoom);
  const scaleFactor = Math.pow(2, mapZoom - z);
  const tileSize = 256 * scaleFactor;
  const center = latLonToWorld(mapLat, mapLon, z);
  const startCol = Math.floor((center.x - (w/2)/scaleFactor) / 256) - 1;
  const endCol = Math.ceil((center.x + (w/2)/scaleFactor) / 256) + 1;
  const startRow = Math.floor((center.y - (h/2)/scaleFactor) / 256) - 1;
  const endRow = Math.ceil((center.y + (h/2)/scaleFactor) / 256) + 1;

  ctx.save();
  if (mapLayer === 'dark') {
    ctx.filter = 'invert(0.95) hue-rotate(180deg) brightness(0.84) contrast(1.08) saturate(0.55)';
  }
  for (let col = startCol; col <= endCol; col++) {
    for (let row = startRow; row <= endRow; row++) {
      const t = getTile(z, col, row);
      if (t && t.ok) {
        const dx = w/2 + (col * 256 - center.x) * scaleFactor;
        const dy = h/2 + (row * 256 - center.y) * scaleFactor;
        ctx.drawImage(t.img, dx, dy, tileSize + 0.6, tileSize + 0.6);
      }
    }
  }
  ctx.restore();

  // 2. Observer Home Marker & Coverage Radius Circle
  const homePt = latLonToScreen(cfg.lat, cfg.lon);
  const edgePt = latLonToScreen(cfg.lat + cfg.radius / 60.0, cfg.lon);
  const radPx = Math.abs(homePt.y - edgePt.y);
  ctx.save();
  ctx.strokeStyle = 'rgba(56,189,248,0.28)';
  ctx.lineWidth = 1.2;
  ctx.setLineDash([6, 6]);
  ctx.beginPath();
  ctx.arc(homePt.x, homePt.y, radPx, 0, Math.PI * 2);
  ctx.stroke();
  ctx.restore();

  ctx.fillStyle = '#38bdf8';
  ctx.beginPath(); ctx.arc(homePt.x, homePt.y, 5, 0, Math.PI * 2); ctx.fill();
  ctx.strokeStyle = '#fff'; ctx.lineWidth = 1.5; ctx.stroke();

  // 2b. Switchable Airport, Runway & ILS Localizer Overlay
  const mapNmToPx = Math.abs(latLonToScreen(mapLat, mapLon).y - latLonToScreen(mapLat + 1 / 60.0, mapLon).y);
  drawAirportsOverlay((la, lo) => latLonToScreen(la, lo), mapNmToPx, mapZoom >= 8.5);

  // 3. Selected Aircraft Route (Origin -> Aircraft -> Destination) & Full Breadcrumb Trail
  if (selectedIcao && aircraftMap.has(selectedIcao)) {
    const selAc = aircraftMap.get(selectedIcao);
    const selVp = getVisualPos(selAc, nowMs);
    const bestRt = getBestRoute(metaCache.get(selectedIcao));

    if (bestRt && bestRt.origin.lat != null && bestRt.destination.lat != null) {
      // Completed leg (Origin -> Aircraft) as subtle solid arc
      const doneArc = greatCirclePoints(bestRt.origin.lat, bestRt.origin.lon, selVp.lat, selVp.lon, 36);
      ctx.save();
      ctx.strokeStyle = 'rgba(52,211,153,0.45)';
      ctx.lineWidth = 2;
      ctx.beginPath();
      doneArc.forEach((pt, idx) => {
        const s = latLonToScreen(pt[0], pt[1]);
        if (idx === 0) ctx.moveTo(s.x, s.y); else ctx.lineTo(s.x, s.y);
      });
      ctx.stroke();

      // Remaining leg (Aircraft -> Destination) as dashed sky-blue arc
      const remArc = greatCirclePoints(selVp.lat, selVp.lon, bestRt.destination.lat, bestRt.destination.lon, 44);
      ctx.strokeStyle = 'rgba(56,189,248,0.65)';
      ctx.lineWidth = 2.2;
      ctx.setLineDash([7, 5]);
      ctx.beginPath();
      remArc.forEach((pt, idx) => {
        const s = latLonToScreen(pt[0], pt[1]);
        if (idx === 0) ctx.moveTo(s.x, s.y); else ctx.lineTo(s.x, s.y);
      });
      ctx.stroke();
      ctx.restore();

      // Origin & Destination Pins
      drawAirportPin(bestRt.origin.lat, bestRt.origin.lon, bestRt.origin.code || 'DEP', '#34d399');
      drawAirportPin(bestRt.destination.lat, bestRt.destination.lon, bestRt.destination.code || 'ARR', '#fbbf24');
    }

    // Breadcrumb Trail (Full OpenSky historical trace + live breadcrumbs -> live aircraft pos)
    const trail = getCombinedTrail(selectedIcao);
    const drawPts = trail.length > 0 ? trail.concat([[selVp.lat, selVp.lon, selAc.alt === 'ground' ? 0 : selAc.alt]]) : [];
    if (drawPts.length >= 2) {
      for (let i = 1; i < drawPts.length; i++) {
        const p1 = latLonToScreen(drawPts[i-1][0], drawPts[i-1][1]);
        const p2 = latLonToScreen(drawPts[i][0], drawPts[i][1]);
        ctx.strokeStyle = altColor(drawPts[i][2], selAc.sqk);
        ctx.lineWidth = 3;
        ctx.beginPath();
        ctx.moveTo(p1.x, p1.y);
        ctx.lineTo(p2.x, p2.y);
        ctx.stroke();
      }
      // Breadcrumb dots along the flight path
      const step = Math.max(1, Math.floor(drawPts.length / 40));
      for (let i = 0; i < drawPts.length - 1; i += step) {
        const p = latLonToScreen(drawPts[i][0], drawPts[i][1]);
        ctx.fillStyle = altColor(drawPts[i][2], selAc.sqk);
        ctx.beginPath(); ctx.arc(p.x, p.y, 2.5, 0, Math.PI * 2); ctx.fill();
      }
    }
  }

  // 4. Aircraft Markers (limited by filter, viewport & current zoom level)
  screenTargets = [];
  const inView = [];
  for (const ac of aircraftMap.values()) {
    if (!matchesFilter(ac)) continue;
    const vp = getVisualPos(ac, nowMs);
    const p = latLonToScreen(vp.lat, vp.lon);
    if (p.x < -30 || p.x > w + 30 || p.y < -30 || p.y > h + 30) continue;
    const isSel = ac.hex === selectedIcao;
    const isEmg = ac.sqk === '7700' || ac.sqk === '7600' || ac.sqk === '7500';
    const centerDist = Math.hypot(p.x - w / 2, p.y - h / 2);
    const altNum = ac.alt === 'ground' ? -1 : Number(ac.alt || 0);
    inView.push({ ac, p, isSel, isEmg, centerDist, altNum });
  }

  const maxVisible = getZoomMaxPlanes(Math.floor(mapZoom));
  inView.sort((a, b) => {
    if (a.isSel !== b.isSel) return a.isSel ? -1 : 1;
    if (a.isEmg !== b.isEmg) return a.isEmg ? -1 : 1;
    // When zoomed out, prioritize higher-altitude / major traffic; when zoomed in, closest to center
    if (mapZoom < 8) return b.altNum - a.altNum;
    return a.centerDist - b.centerDist;
  });

  const visibleList = inView.slice(0, maxVisible);
  const maxLabels = mapZoom >= 10 ? 999 : mapZoom >= 9 ? 28 : mapZoom >= 8 ? 16 : 8;

  for (let idx = 0; idx < visibleList.length; idx++) {
    const { ac, p, isSel, isEmg } = visibleList[idx];
    const col = altColor(ac.alt, ac.sqk);
    drawPlaneIcon(p.x, p.y, ac.track, col, isSel, ac.isHeli);
    if (isSel || isEmg || idx < maxLabels) {
      drawAircraftTag(p.x, p.y, ac, col, isSel);
    }
    screenTargets.push({ x: p.x, y: p.y, hex: ac.hex });
  }
  window._lastVisibleCount = visibleList.length;
}

function drawAirportPin(lat, lon, code, color) {
  const p = latLonToScreen(lat, lon);
  ctx.save();
  ctx.fillStyle = color;
  ctx.beginPath(); ctx.arc(p.x, p.y, 6, 0, Math.PI * 2); ctx.fill();
  ctx.strokeStyle = '#080d14'; ctx.lineWidth = 2; ctx.stroke();
  ctx.font = 'bold 11px ui-monospace, Consolas, monospace';
  const tw = ctx.measureText(code).width;
  ctx.fillStyle = 'rgba(8,13,20,0.88)';
  ctx.fillRect(p.x - tw/2 - 5, p.y - 24, tw + 10, 16);
  ctx.strokeStyle = color; ctx.lineWidth = 1;
  ctx.strokeRect(p.x - tw/2 - 5, p.y - 24, tw + 10, 16);
  ctx.fillStyle = color;
  ctx.fillText(code, p.x - tw/2, p.y - 12);
  ctx.restore();
}

// ---- Render Polar ATC Radar View ----
function renderRadar() {
  const w = canvas.width, h = canvas.height;
  ctx.fillStyle = '#050a11';
  ctx.fillRect(0, 0, w, h);

  const cx = w / 2, cy = h / 2;
  const maxR = Math.max(80, Math.min(w, h) / 2 - 28);

  // Disc background
  const bg = ctx.createRadialGradient(cx, cy, 10, cx, cy, maxR);
  bg.addColorStop(0, '#0b1c2c');
  bg.addColorStop(0.7, '#06111c');
  bg.addColorStop(1, '#040910');
  ctx.fillStyle = bg;
  ctx.beginPath(); ctx.arc(cx, cy, maxR, 0, Math.PI * 2); ctx.fill();

  // Geo-aligned Map Overlay clipped strictly inside the radar circle (smoothly follows radarLat/radarLon)
  if (radarMapOpacity > 0.01) {
    const metersPerRadarRadius = cfg.radius * 1852.0;
    const cosLat = Math.max(0.15, Math.cos(radarLat * DEG));
    const exactZoom = Math.log2((maxR * 40075016.686 * cosLat) / (256.0 * metersPerRadarRadius));
    const clampedZ = Math.max(3, Math.min(15, exactZoom));
    const tileZ = Math.round(clampedZ);
    const sf = Math.pow(2, clampedZ - tileZ);
    const tSize = 256 * sf;
    const rCenter = latLonToWorld(radarLat, radarLon, tileZ);
    const cStart = Math.floor((rCenter.x - maxR / sf) / 256) - 1;
    const cEnd = Math.ceil((rCenter.x + maxR / sf) / 256) + 1;
    const rStart = Math.floor((rCenter.y - maxR / sf) / 256) - 1;
    const rEnd = Math.ceil((rCenter.y + maxR / sf) / 256) + 1;

    ctx.save();
    ctx.beginPath();
    ctx.arc(cx, cy, maxR - 1, 0, Math.PI * 2);
    ctx.clip();
    ctx.globalAlpha = radarMapOpacity;
    if (mapLayer === 'dark') {
      ctx.filter = 'invert(0.95) hue-rotate(180deg) brightness(0.84) contrast(1.08) saturate(0.55)';
    }
    for (let col = cStart; col <= cEnd; col++) {
      for (let row = rStart; row <= rEnd; row++) {
        const t = getTile(tileZ, col, row);
        if (t && t.ok) {
          const dx = cx + (col * 256 - rCenter.x) * sf;
          const dy = cy + (row * 256 - rCenter.y) * sf;
          ctx.drawImage(t.img, dx, dy, tSize + 0.6, tSize + 0.6);
        }
      }
    }
    ctx.restore();
  }

  // Outer radar bezel ring
  ctx.strokeStyle = 'rgba(56,189,248,0.6)'; ctx.lineWidth = 1.5;
  ctx.beginPath(); ctx.arc(cx, cy, maxR, 0, Math.PI * 2); ctx.stroke();

  // Range Rings (supports crisp decimal NM when zoomed in < 10 NM)
  [0.25, 0.5, 0.75, 1.0].forEach(f => {
    const r = maxR * f;
    ctx.strokeStyle = 'rgba(56,189,248,0.18)'; ctx.lineWidth = 1;
    ctx.beginPath(); ctx.arc(cx, cy, r, 0, Math.PI * 2); ctx.stroke();
    ctx.fillStyle = 'rgba(148,184,218,0.75)'; ctx.font = '10px ui-monospace, Consolas, monospace';
    const val = cfg.radius * f;
    const lbl = val < 10 ? `${val.toFixed(1)} NM` : `${Math.round(val)} NM`;
    ctx.fillText(lbl, cx + 5, cy - r + 13);
  });

  // Compass ticks & crosshairs
  ctx.strokeStyle = 'rgba(56,189,248,0.16)';
  ctx.beginPath();
  ctx.moveTo(cx - maxR, cy); ctx.lineTo(cx + maxR, cy);
  ctx.moveTo(cx, cy - maxR); ctx.lineTo(cx, cy + maxR);
  ctx.stroke();

  for (let deg = 0; deg < 360; deg += 30) {
    const rad = (deg - 90) * DEG;
    const r1 = maxR - 7, r2 = maxR;
    ctx.strokeStyle = 'rgba(56,189,248,0.35)';
    ctx.beginPath();
    ctx.moveTo(cx + Math.cos(rad)*r1, cy + Math.sin(rad)*r1);
    ctx.lineTo(cx + Math.cos(rad)*r2, cy + Math.sin(rad)*r2);
    ctx.stroke();
    const lbl = deg===0?'N':deg===90?'E':deg===180?'S':deg===270?'W':String(deg).padStart(3,'0');
    ctx.fillStyle = 'rgba(186,230,253,0.7)'; ctx.font = 'bold 10px ui-monospace, Consolas, monospace';
    ctx.fillText(lbl, cx + Math.cos(rad)*(maxR+12) - 9, cy + Math.sin(rad)*(maxR+12) + 4);
  }

  // Smooth Blue Phosphor Sweep
  const wedge = 0.85;
  if (typeof ctx.createConicGradient === 'function') {
    const g = ctx.createConicGradient(sweepAngle - wedge, cx, cy);
    g.addColorStop(0, 'rgba(37,99,235,0)');
    g.addColorStop(wedge / (Math.PI * 2), 'rgba(56,189,248,0.34)');
    g.addColorStop(1, 'rgba(37,99,235,0)');
    ctx.fillStyle = g;
  } else {
    ctx.fillStyle = 'rgba(56,189,248,0.18)';
  }
  ctx.beginPath(); ctx.moveTo(cx, cy); ctx.arc(cx, cy, maxR, sweepAngle - wedge, sweepAngle); ctx.closePath(); ctx.fill();

  ctx.strokeStyle = '#bae6fd'; ctx.lineWidth = 2;
  ctx.beginPath(); ctx.moveTo(cx, cy); ctx.lineTo(cx + Math.cos(sweepAngle)*maxR, cy + Math.sin(sweepAngle)*maxR); ctx.stroke();

  function polarProject(lat, lon) {
    const d = haversineNm(radarLat, radarLon, lat, lon);
    const b = (bearingDeg(radarLat, radarLon, lat, lon) - 90) * DEG;
    const r = (d / cfg.radius) * maxR;
    return { x: cx + Math.cos(b) * r, y: cy + Math.sin(b) * r, d };
  }

  // Switchable Airport, Runway & ILS Localizer Overlay inside the Radar Disc
  if (showAirports) {
    ctx.save();
    ctx.beginPath(); ctx.arc(cx, cy, maxR - 1, 0, Math.PI * 2); ctx.clip();
    drawAirportsOverlay(
      (la, lo) => { const p = polarProject(la, lo); return p.d <= cfg.radius * 1.15 ? p : null; },
      maxR / cfg.radius,
      cfg.radius <= 60
    );
    ctx.restore();
  }

  // Selected Aircraft Route (Origin -> Aircraft -> Destination) & Breadcrumb Trail on Radar Scope
  const nowMs = Date.now();
  if (selectedIcao && aircraftMap.has(selectedIcao)) {
    const selAc = aircraftMap.get(selectedIcao);
    const selVp = getVisualPos(selAc, nowMs);
    const bestRt = getBestRoute(metaCache.get(selectedIcao));
    const trail = getCombinedTrail(selectedIcao);
    const drawPts = trail.length > 0 ? trail.concat([[selVp.lat, selVp.lon, selAc.alt === 'ground' ? 0 : selAc.alt]]) : [];
    ctx.save();
    ctx.beginPath(); ctx.arc(cx, cy, maxR - 1, 0, Math.PI * 2); ctx.clip();

    if (bestRt && bestRt.origin.lat != null && bestRt.destination.lat != null) {
      // Completed leg (Origin -> Aircraft) as subtle solid green arc
      const doneArc = greatCirclePoints(bestRt.origin.lat, bestRt.origin.lon, selVp.lat, selVp.lon, 36);
      ctx.strokeStyle = 'rgba(52,211,153,0.45)';
      ctx.lineWidth = 2;
      ctx.beginPath();
      doneArc.forEach((pt, idx) => {
        const s = polarProject(pt[0], pt[1]);
        if (idx === 0) ctx.moveTo(s.x, s.y); else ctx.lineTo(s.x, s.y);
      });
      ctx.stroke();

      // Remaining leg (Aircraft -> Destination) as dashed sky-blue projected line
      const remArc = greatCirclePoints(selVp.lat, selVp.lon, bestRt.destination.lat, bestRt.destination.lon, 44);
      ctx.strokeStyle = 'rgba(56,189,248,0.72)';
      ctx.lineWidth = 2.2;
      ctx.setLineDash([7, 5]);
      ctx.beginPath();
      remArc.forEach((pt, idx) => {
        const s = polarProject(pt[0], pt[1]);
        if (idx === 0) ctx.moveTo(s.x, s.y); else ctx.lineTo(s.x, s.y);
      });
      ctx.stroke();
      ctx.setLineDash([]);

      // Origin & Destination Pins if within radar circle
      const op = polarProject(bestRt.origin.lat, bestRt.origin.lon);
      if (op.d <= cfg.radius) {
        ctx.fillStyle = '#34d399';
        ctx.beginPath(); ctx.arc(op.x, op.y, 5, 0, Math.PI * 2); ctx.fill();
        ctx.font = 'bold 10px ui-monospace, Consolas, monospace';
        ctx.fillText(bestRt.origin.code || 'DEP', op.x + 8, op.y + 3);
      }
      const dp = polarProject(bestRt.destination.lat, bestRt.destination.lon);
      if (dp.d <= cfg.radius) {
        ctx.fillStyle = '#fbbf24';
        ctx.beginPath(); ctx.arc(dp.x, dp.y, 5, 0, Math.PI * 2); ctx.fill();
        ctx.font = 'bold 10px ui-monospace, Consolas, monospace';
        ctx.fillText(bestRt.destination.code || 'ARR', dp.x + 8, dp.y + 3);
      }
    }

    if (drawPts.length >= 2) {
      for (let i = 1; i < drawPts.length; i++) {
        const p1 = polarProject(drawPts[i-1][0], drawPts[i-1][1]);
        const p2 = polarProject(drawPts[i][0], drawPts[i][1]);
        ctx.strokeStyle = altColor(drawPts[i][2], selAc.sqk);
        ctx.lineWidth = 2.4;
        ctx.beginPath(); ctx.moveTo(p1.x, p1.y); ctx.lineTo(p2.x, p2.y); ctx.stroke();
      }
    }
    ctx.restore();
  }

  // Aircraft Blips on Radar Scope
  screenTargets = [];
  for (const ac of aircraftMap.values()) {
    if (!matchesFilter(ac)) continue;
    const vp = getVisualPos(ac, nowMs);
    const p = polarProject(vp.lat, vp.lon);
    if (p.d > cfg.radius * 1.05) continue;
    const isSel = ac.hex === selectedIcao;
    const col = altColor(ac.alt, ac.sqk);
    drawPlaneIcon(p.x, p.y, ac.track, col, isSel, ac.isHeli);
    drawAircraftTag(p.x, p.y, ac, col, isSel);
    screenTargets.push({ x: p.x, y: p.y, hex: ac.hex });
  }

  // Center Hub
  ctx.fillStyle = '#bae6fd';
  ctx.beginPath(); ctx.arc(cx, cy, 4, 0, Math.PI * 2); ctx.fill();
}

function getCombinedTrail(hex) {
  const hist = traceCache.get(hex) || [];
  const live = liveTrails.get(hex) || [];
  if (hist.length === 0) return live;
  if (live.length === 0) return hist;
  return hist.concat(live);
}

// ---- Animation Loop (skips rendering while browser tab is hidden to save CPU) ----
function animate() {
  if (!document.hidden) {
    const nowMs = Date.now();
    sweepAngle = (sweepAngle + 0.036) % (Math.PI * 2);

    // Always ease zoom (works both while following and while free-panning!)
    if (Math.abs(targetMapZoom - mapZoom) > 0.002) {
      mapZoom += (targetMapZoom - mapZoom) * 0.24;
    } else {
      mapZoom = targetMapZoom;
    }

    if (followSelected && selectedIcao && aircraftMap.has(selectedIcao)) {
      const vp = getVisualPos(aircraftMap.get(selectedIcao), nowMs);
      mapLat += (vp.lat - mapLat) * 0.14;
      mapLon += (vp.lon - mapLon) * 0.14;
      radarLat += (vp.lat - radarLat) * 0.14;
      radarLon += (vp.lon - radarLon) * 0.14;
      targetMapLat = mapLat;
      targetMapLon = mapLon;
    } else {
      radarLat += (cfg.lat - radarLat) * 0.16;
      radarLon += (cfg.lon - radarLon) * 0.16;
      if (useCameraEase && !isDragging) {
        mapLat += (targetMapLat - mapLat) * 0.18;
        mapLon += (targetMapLon - mapLon) * 0.18;
        if (Math.abs(targetMapLat - mapLat) < 0.00005 && Math.abs(targetMapLon - mapLon) < 0.00005) {
          mapLat = targetMapLat; mapLon = targetMapLon;
          useCameraEase = false;
        }
      }
    }

    if (viewMode === 'map') renderMap(); else renderRadar();
  }
  requestAnimationFrame(animate);
}

let saveCfgTimer = null;
function saveUiSettings(immediate = false) {
  const opPct = Math.round(radarMapOpacity * 100);
  try {
    localStorage.setItem('adsb_ui_settings', JSON.stringify({
      view: viewMode, layer: mapLayer, zoom: Number(targetMapZoom.toFixed(2)),
      opacity: opPct, filter: typeFilter, radius: cfg.radius, airports: showAirports
    }));
    localStorage.setItem('adsb_radar_opacity', String(opPct));
  } catch (e) {}

  const send = () => {
    const body = new URLSearchParams({
      name: cfg.name, lat: cfg.lat.toFixed(5), lon: cfg.lon.toFixed(5),
      radius: cfg.radius, view: viewMode, layer: mapLayer,
      zoom: targetMapZoom.toFixed(2), opacity: opPct, filter: typeFilter,
      airports: showAirports ? '1' : '0'
    });
    fetch('/api/config', { method: 'POST', body }).catch(() => {});
  };
  if (saveCfgTimer) clearTimeout(saveCfgTimer);
  if (immediate) send(); else saveCfgTimer = setTimeout(send, 1200);
}

function applyUiSettings(s) {
  if (!s) return;
  if (s.layer && ['dark','gmaps','ghyb','sat'].includes(s.layer)) setLayer(s.layer, false);
  if (typeof s.zoom === 'number' && s.zoom >= 4 && s.zoom <= 15) {
    mapZoom = s.zoom; targetMapZoom = s.zoom;
  }
  if (typeof s.opacity === 'number' && s.opacity >= 0 && s.opacity <= 100) {
    radarMapOpacity = s.opacity / 100;
    opacitySlider.value = Math.round(s.opacity);
    opacityVal.textContent = Math.round(s.opacity) + '%';
  }
  if (s.filter && ['all','commercial','military','light','helicopter','glider','microlight'].includes(s.filter)) {
    typeFilter = s.filter;
    document.getElementById('typeFilter').value = s.filter;
  }
  if (typeof s.airports === 'boolean') {
    showAirports = s.airports;
    document.getElementById('btnAirports').classList.toggle('active', showAirports);
  }
  if (s.view === 'radar') setViewMode('radar', false);
  else if (s.view === 'map') setViewMode('map', false);
}

// ---- Data Fetching ----
async function loadConfig() {
  try {
    const cached = localStorage.getItem('adsb_ui_settings');
    if (cached) applyUiSettings(JSON.parse(cached));
  } catch (e) {}
  try {
    const res = await fetch('/api/config');
    const d = await res.json();
    cfg.lat = d.lat || 51.4700;
    cfg.lon = d.lon || -0.4543;
    cfg.radius = d.radius || 80;
    cfg.name = d.name || 'HOME BASE';
    mapLat = cfg.lat; mapLon = cfg.lon;
    targetMapLat = cfg.lat; targetMapLon = cfg.lon;
    radarLat = cfg.lat; radarLon = cfg.lon;
    applyUiSettings({ view: d.view, layer: d.layer, zoom: d.zoom, opacity: d.opacity, filter: d.filter, airports: d.airports });
  } catch (e) {}
}

function getViewportRadiusNm() {
  if (viewMode !== 'map') return cfg.radius;
  const c = latLonToWorld(mapLat, mapLon, mapZoom);
  const corner = worldToLatLon(c.x + canvas.width / 2, c.y + canvas.height / 2, mapZoom);
  const diagNm = haversineNm(mapLat, mapLon, corner.lat, corner.lon);
  return Math.max(10, Math.min(250, Math.round(diagNm)));
}

let pollTimerId = null;
let isBusyEsp32 = false;
let consecutiveFails = 0;

function scheduleNextPoll(ms = 5000) {
  if (pollTimerId) clearTimeout(pollTimerId);
  pollTimerId = setTimeout(pollAircraft, ms);
}

function capMapSize(map, maxEntries = 120) {
  while (map.size > maxEntries) {
    const firstKey = map.keys().next().value;
    if (firstKey === selectedIcao) break;
    map.delete(firstKey);
  }
}

async function fetchWithTimeout(url, timeoutMs = 12000) {
  const ctrl = new AbortController();
  const id = setTimeout(() => ctrl.abort(), timeoutMs);
  try {
    return await fetch(url, { signal: ctrl.signal });
  } finally {
    clearTimeout(id);
  }
}

async function pollAircraft() {
  if (document.hidden) {
    scheduleNextPoll(3000);
    return;
  }
  if (isBusyEsp32) {
    scheduleNextPoll(1500);
    return;
  }
  isBusyEsp32 = true;
  try {
    const qLat = (viewMode === 'map')
      ? mapLat
      : (followSelected && selectedIcao && aircraftMap.has(selectedIcao) ? aircraftMap.get(selectedIcao).lat : cfg.lat);
    const qLon = (viewMode === 'map')
      ? mapLon
      : (followSelected && selectedIcao && aircraftMap.has(selectedIcao) ? aircraftMap.get(selectedIcao).lon : cfg.lon);
    const qDist = getViewportRadiusNm();
    const res = await fetchWithTimeout(`/api/aircraft?lat=${qLat.toFixed(4)}&lon=${qLon.toFixed(4)}&dist=${qDist}`, 12000);
    if (!res.ok) throw new Error('HTTP ' + res.status);
    const data = await res.json();
    if (data.error && !data.ac?.length) throw new Error(data.error);
    const list = data.ac || data.aircraft || [];
    const seen = new Set();
    consecutiveFails = 0;

    for (const raw of list) {
      if (raw.lat == null || raw.lon == null || !raw.hex) continue;
      const hex = String(raw.hex).toLowerCase();
      seen.add(hex);
      const cs = String(raw.flight || '').trim();
      const alt = raw.alt_baro === 'ground' ? 'ground' : (Number(raw.alt_baro ?? raw.alt_geom ?? 0) || 0);
      const spd = Math.round(Number(raw.gs || 0));
      const trk = Math.round(Number(raw.track || 0));
      const vrate = Math.round(Number(raw.baro_rate ?? raw.geom_rate ?? 0));
      const dist = haversineNm(cfg.lat, cfg.lon, raw.lat, raw.lon);
      const brg = Math.round(bearingDeg(cfg.lat, cfg.lon, raw.lat, raw.lon));
      const reg = String(raw.r || '').trim();
      const type = String(raw.t || '').trim();
      const sqk = String(raw.squawk || '').trim();
      const cat = String(raw.category || '');
      const kind = classifyAircraft(cat, type, cs, raw.dbFlags);
      const isHeli = (kind === 'helicopter') || (cat === 'A7') || /^(R22|R44|R66|EC\d|H1\d|H2\d|H4\d|H5\d|H6\d|AS3|AS5|AW1|A109|A139|B06|B212|B407|B412|B429|S76|S92|CH47|UH60|H64|PUMA|LYNX|NH90)/.test(type.toUpperCase());

      const meta = metaCache.get(hex);
      const commIata = meta && meta.route && meta.route.response && meta.route.response.flightroute
        ? (meta.route.response.flightroute.callsign_iata || '') : '';

      const prevAc = aircraftMap.get(hex);
      const prevVis = prevAc ? getVisualPos(prevAc, Date.now()) : null;
      const ac = {
        hex, callsign: cs, commIata,
        label: commIata || cs || reg || hex.toUpperCase(),
        lat: Number(raw.lat), lon: Number(raw.lon),
        prevVisLat: prevVis ? prevVis.lat : null,
        prevVisLon: prevVis ? prevVis.lon : null,
        alt, spd, trk, track: trk, vrate, dist, brg, reg, type, sqk, cat, kind, isHeli,
        ts: Date.now()
      };
      aircraftMap.set(hex, ac);

      // Accumulate live breadcrumb
      let lt = liveTrails.get(hex);
      if (!lt) { lt = []; liveTrails.set(hex, lt); }
      const last = lt[lt.length - 1];
      if (!last || Math.abs(last[0] - ac.lat) > 0.002 || Math.abs(last[1] - ac.lon) > 0.002) {
        lt.push([ac.lat, ac.lon, alt === 'ground' ? 0 : alt]);
        if (lt.length > 250) lt.shift();
      }
    }

    for (const hex of Array.from(aircraftMap.keys())) {
      if (!seen.has(hex) && hex !== selectedIcao) {
        aircraftMap.delete(hex);
        liveTrails.delete(hex);
      }
    }
    capMapSize(metaCache, 120);
    capMapSize(traceCache, 80);
    capMapSize(photoCache, 120);

    document.getElementById('statusDot').classList.remove('err');
    const matchedArr = Array.from(aircraftMap.values()).filter(a => typeFilter === 'all' || a.kind === typeFilter);
    const matchedCount = matchedArr.length;

    // Auto-expand zoom/radius if active filter shows 0 aircraft
    let expandingNow = false;
    if (typeFilter !== 'all' && matchedCount === 0 && autoExpandActive) {
      if (viewMode === 'map' && targetMapZoom > 5.0 && qDist < 245) {
        targetMapZoom = Math.max(4.5, targetMapZoom - 1.2);
        expandingNow = true;
      } else if (viewMode === 'radar' && cfg.radius < 250) {
        cfg.radius = Math.min(250, cfg.radius + 45);
        expandingNow = true;
      } else {
        autoExpandActive = false;
      }
    } else if (matchedCount > 0) {
      autoExpandActive = false;
    }

    const visTxt = (typeFilter !== 'all')
      ? `${matchedCount} ${typeFilter.toUpperCase()}`
      : ((viewMode === 'map' && typeof window._lastVisibleCount === 'number' && window._lastVisibleCount < aircraftMap.size)
          ? `${window._lastVisibleCount}/${aircraftMap.size} AC`
          : `${aircraftMap.size} AC`);
    document.getElementById('statsPill').textContent = expandingNow
      ? `Expanding for ${typeFilter}... (${qDist} NM)`
      : `${visTxt} | ${cfg.name} (${qDist} NM)`;
    renderList();
    if (selectedIcao && aircraftMap.has(selectedIcao)) updateDetailPanel();
    if (expandingNow) {
      isBusyEsp32 = false;
      scheduleNextPoll(1200);
      return;
    }
  } catch (e) {
    consecutiveFails++;
    if (consecutiveFails >= 2) {
      document.getElementById('statusDot').classList.add('err');
      document.getElementById('statsPill').textContent = 'Feed Offline - Retrying...';
    }
  } finally {
    isBusyEsp32 = false;
  }
  scheduleNextPoll(5000);
}

async function selectAircraft(hex, centerOnMap = false) {
  selectedIcao = hex;
  const ac = aircraftMap.get(hex);
  if (!ac) return;
  if (centerOnMap) {
    const vp = getVisualPos(ac, Date.now());
    targetMapLat = vp.lat; targetMapLon = vp.lon;
    if (targetMapZoom < 9) targetMapZoom = 9;
    useCameraEase = true;
  }
  document.getElementById('detailPanel').classList.add('open');
  updateDetailPanel();
  renderList();

  // 1. Instant direct-from-browser HD photo lookup via Planespotters.net (~150-250ms, zero ESP32 load)
  if (!photoCache.has(hex)) {
    fetch(`https://api.planespotters.net/pub/photos/hex/${encodeURIComponent(hex)}`)
      .then(r => r.ok ? r.json() : null)
      .then(d => {
        const p = d && d.photos && d.photos[0];
        const url = p && ((p.thumbnail_large && p.thumbnail_large.src) || (p.thumbnail && p.thumbnail.src));
        photoCache.set(hex, url ? { url, credit: p.photographer || '' } : null);
        if (selectedIcao === hex) updateDetailPanel();
      })
      .catch(() => { photoCache.set(hex, null); });
  }

  // Wait briefly if a background poll is in flight so ESP32 handles 1 TLS request at a time
  let waitCount = 0;
  while (isBusyEsp32 && waitCount < 30) { await new Promise(r => setTimeout(r, 150)); waitCount++; }

  // Fetch enriched metadata (photo, commercial flight ID, route)
  if (!metaCache.has(hex)) {
    isBusyEsp32 = true;
    try {
      const res = await fetch(`/api/meta?icao=${encodeURIComponent(hex)}&cs=${encodeURIComponent(ac.callsign)}`);
      const m = await res.json();
      metaCache.set(hex, m);
      const fr = m && m.route && m.route.response && m.route.response.flightroute;
      if (fr && fr.callsign_iata && aircraftMap.has(hex)) {
        aircraftMap.get(hex).commIata = fr.callsign_iata;
        aircraftMap.get(hex).label = fr.callsign_iata;
      }
      if (selectedIcao === hex) { updateDetailPanel(); renderList(); }
    } catch (e) {} finally { isBusyEsp32 = false; }
  }

  // Fetch historical breadcrumb trace from OpenSky Network (full flight from takeoff)
  if (!traceCache.has(hex)) {
    isBusyEsp32 = true;
    try {
      const res = await fetch(`/api/trace?icao=${encodeURIComponent(hex)}`);
      const tr = await res.json();
      const pts = [];
      if (tr && Array.isArray(tr.path)) {
        // OpenSky format: [time, lat, lon, baro_alt_meters, track, on_ground]
        for (const p of tr.path) {
          if (Array.isArray(p) && p.length >= 3 && typeof p[1] === 'number' && typeof p[2] === 'number') {
            const altFt = (typeof p[3] === 'number') ? Math.round(p[3] * 3.28084) : 0;
            pts.push([p[1], p[2], altFt]);
          }
        }
      } else if (tr && Array.isArray(tr.trace)) {
        for (const p of tr.trace) {
          if (Array.isArray(p) && p.length >= 3 && typeof p[1] === 'number' && typeof p[2] === 'number') {
            pts.push([p[1], p[2], Number(p[3] || 0)]);
          }
        }
      }
      traceCache.set(hex, pts);
    } catch (e) { traceCache.set(hex, []); } finally { isBusyEsp32 = false; }
  }
}

function updateDetailPanel() {
  const ac = aircraftMap.get(selectedIcao);
  if (!ac) return;
  const meta = metaCache.get(selectedIcao);
  const acMeta = meta && meta.aircraft && meta.aircraft.response && meta.aircraft.response.aircraft;
  const rt = meta && meta.route && meta.route.response && meta.route.response.flightroute;

  document.getElementById('dCallsign').textContent = ac.callsign || ac.reg || ac.hex.toUpperCase();
  const commEl = document.getElementById('dCommId');
  const commId = (rt && (rt.callsign_iata || rt.callsign_icao)) || ac.commIata || '';
  if (commId && commId !== ac.callsign) {
    commEl.textContent = commId; commEl.style.display = 'inline-block';
  } else commEl.style.display = 'none';

  const emgEl = document.getElementById('dEmg');
  if (ac.sqk === '7700' || ac.sqk === '7600' || ac.sqk === '7500') {
    emgEl.textContent = `SQUAWK ${ac.sqk}`; emgEl.style.display = 'inline-block';
  } else emgEl.style.display = 'none';

  const airline = (rt && rt.airline && rt.airline.name) || (acMeta && acMeta.registered_owner) || 'Operator Unknown';
  const model = acMeta ? `${acMeta.manufacturer || ''} ${acMeta.type || ''}`.trim() : ac.type;
  document.getElementById('dAirline').textContent = `${airline}${model ? ' • ' + model : ''}`;

  // Photo (prefer instant HD Planespotters, fallback to full-resolution adsbdb photo)
  const psPhoto = photoCache.get(selectedIcao);
  const fullFallback = acMeta && (acMeta.url_photo || acMeta.url_photo_thumbnail);
  const photoUrl = (psPhoto && psPhoto.url) || fullFallback || '';
  const img = document.getElementById('acPhoto');
  const fb = document.getElementById('photoFallback');
  if (photoUrl) {
    if (img.src !== photoUrl) img.src = photoUrl;
    img.style.display = 'block'; fb.style.display = 'none';
    img.onerror = () => {
      if (fullFallback && img.src !== fullFallback) { img.src = fullFallback; return; }
      img.style.display = 'none'; fb.textContent = 'No Aircraft Photo'; fb.style.display = 'flex';
    };
  } else {
    img.style.display = 'none';
    fb.textContent = (!photoCache.has(selectedIcao) && !meta) ? 'Loading HD Photo...' : 'No Aircraft Photo';
    fb.style.display = 'flex';
  }

  // Route Start -> Finish (prefers fresher hexdb.io route, falls back to adsbdb)
  const bestRt = getBestRoute(meta);
  if (bestRt) {
    document.getElementById('dOrigCode').textContent = bestRt.origin.code;
    document.getElementById('dOrigCity').textContent = bestRt.origin.city;
    document.getElementById('dDestCode').textContent = bestRt.destination.code;
    document.getElementById('dDestCity').textContent = bestRt.destination.city;
    if (bestRt.origin.lat != null && bestRt.destination.lat != null) {
      const total = haversineNm(bestRt.origin.lat, bestRt.origin.lon, bestRt.destination.lat, bestRt.destination.lon);
      const rem = haversineNm(ac.lat, ac.lon, bestRt.destination.lat, bestRt.destination.lon);
      const pct = Math.max(2, Math.min(99, Math.round((1 - rem / Math.max(1, total)) * 100)));
      document.getElementById('dRouteBar').style.width = pct + '%';
      document.getElementById('dRoutePct').textContent = `${pct}% • ${Math.round(rem)} NM left`;
    } else {
      document.getElementById('dRouteBar').style.width = '50%';
      document.getElementById('dRoutePct').textContent = 'EN ROUTE';
    }
  } else {
    document.getElementById('dOrigCode').textContent = '---';
    document.getElementById('dOrigCity').textContent = meta ? 'Route unavailable' : 'Fetching route...';
    document.getElementById('dDestCode').textContent = '---';
    document.getElementById('dDestCity').textContent = '';
    document.getElementById('dRouteBar').style.width = '0%';
    document.getElementById('dRoutePct').textContent = '--';
  }

  document.getElementById('dAlt').textContent = ac.alt === 'ground' ? 'GROUND' : `${ac.alt.toLocaleString()} ft`;
  const vrSym = ac.vrate > 120 ? '▲ ' : ac.vrate < -120 ? '▼ ' : '';
  document.getElementById('dVrate').textContent = `${vrSym}${ac.vrate} fpm`;
  document.getElementById('dSpd').textContent = `${ac.spd} kt`;
  document.getElementById('dTrk').textContent = `${String(ac.trk).padStart(3,'0')}°`;
  document.getElementById('dSqk').textContent = ac.sqk || '--';
  document.getElementById('dDist').textContent = `${ac.dist.toFixed(1)} NM / ${ac.brg}°`;
  document.getElementById('dReg').textContent = (acMeta && acMeta.registration) || ac.reg || '--';
  document.getElementById('dType').textContent = ac.type || (acMeta && acMeta.icao_type) || '--';
  document.getElementById('dHex').textContent = ac.hex.toUpperCase();
}

function renderList() {
  const q = searchFilter.toLowerCase();
  const arr = Array.from(aircraftMap.values())
    .filter(a => matchesFilter(a) && (!q || a.callsign.toLowerCase().includes(q) || a.commIata.toLowerCase().includes(q) || a.reg.toLowerCase().includes(q) || a.hex.includes(q) || a.type.toLowerCase().includes(q)))
    .sort((a, b) => a.dist - b.dist);

  document.getElementById('listCount').textContent = `${arr.length} tracked`;
  document.getElementById('acList').innerHTML = arr.map(a => `
    <div class="ac-row ${a.hex === selectedIcao ? 'selected' : ''}" data-hex="${a.hex}">
      <div>
        <div class="ac-cs">${esc(a.callsign || a.reg || a.hex.toUpperCase())} ${a.commIata ? `<span style="color:var(--accent);font-size:0.72rem;">(${esc(a.commIata)})</span>` : ''}</div>
        <div class="ac-sub">${esc(a.type || a.reg || a.hex.toUpperCase())}</div>
      </div>
      <div class="mono" style="color:${altColor(a.alt, a.sqk)}">${a.alt === 'ground' ? 'GND' : a.alt.toLocaleString() + ' ft'}</div>
      <div class="mono">${a.spd} kt</div>
      <div class="mono" style="text-align:right;color:var(--muted)">${a.dist.toFixed(1)} NM</div>
    </div>
  `).join('') || '<div style="padding:18px;color:var(--muted);font-size:0.82rem;">No aircraft matching filter...</div>';

  document.querySelectorAll('.ac-row').forEach(el => {
    el.onclick = () => selectAircraft(el.getAttribute('data-hex'), true);
  });
}

// ---- Interactions ----
function resizeCanvas() {
  canvas.width = viewport.clientWidth;
  canvas.height = viewport.clientHeight;
}
window.addEventListener('resize', resizeCanvas);
resizeCanvas();

canvas.addEventListener('pointerdown', e => {
  isDragging = true; dragMoved = false;
  dragStartX = e.clientX; dragStartY = e.clientY;
  canvas.classList.add('dragging');
});
window.addEventListener('pointermove', e => {
  if (!isDragging || viewMode !== 'map') return;
  const dx = e.clientX - dragStartX, dy = e.clientY - dragStartY;
  if (Math.hypot(dx, dy) > 4) { dragMoved = true; followSelected = false; useCameraEase = false; document.getElementById('btnFollow').classList.remove('follow-on'); document.getElementById('btnFollow').textContent = 'Follow'; }
  const c = latLonToWorld(mapLat, mapLon, mapZoom);
  const next = worldToLatLon(c.x - dx, c.y - dy, mapZoom);
  mapLat = next.lat; mapLon = next.lon;
  targetMapLat = mapLat; targetMapLon = mapLon;
  dragStartX = e.clientX; dragStartY = e.clientY;
});
window.addEventListener('pointerup', e => {
  if (!isDragging) return;
  isDragging = false; canvas.classList.remove('dragging');
  if (dragMoved && viewMode === 'map') {
    scheduleNextPoll(700);
    return;
  }
  if (!dragMoved) {
    const r = canvas.getBoundingClientRect();
    const x = e.clientX - r.left, y = e.clientY - r.top;
    if (pickingHomeOnMap && viewMode === 'map') {
      pickingHomeOnMap = false;
      canvas.style.cursor = 'grab';
      const c = latLonToWorld(mapLat, mapLon, mapZoom);
      const picked = worldToLatLon(c.x + (x - canvas.width / 2), c.y + (y - canvas.height / 2), mapZoom);
      cfg.lat = picked.lat; cfg.lon = picked.lon;
      targetMapLat = cfg.lat; targetMapLon = cfg.lon;
      radarLat = cfg.lat; radarLon = cfg.lon;
      useCameraEase = true;
      fetch('/api/config', { method: 'POST', body: new URLSearchParams({ name: cfg.name, lat: cfg.lat.toFixed(5), lon: cfg.lon.toFixed(5), radius: cfg.radius }) }).catch(() => {});
      document.getElementById('statsPill').textContent = `Home Saved (${cfg.lat.toFixed(4)}, ${cfg.lon.toFixed(4)})`;
      scheduleNextPoll(350);
      return;
    }
    let best = null, bd = 24;
    for (const t of screenTargets) {
      const d = Math.hypot(t.x - x, t.y - y);
      if (d < bd) { bd = d; best = t; }
    }
    if (best) selectAircraft(best.hex, false);
  }
});
function stepRadarRadius(dir) {
  let idx = RADAR_STEPS.findIndex(v => v >= cfg.radius);
  if (idx < 0) idx = RADAR_STEPS.length - 1;
  if (dir < 0) idx = Math.max(0, idx - 1);
  else idx = Math.min(RADAR_STEPS.length - 1, idx + 1);
  cfg.radius = RADAR_STEPS[idx];
  saveUiSettings();
  scheduleNextPoll(550);
}

canvas.addEventListener('wheel', e => {
  e.preventDefault();
  if (viewMode === 'map') {
    targetMapZoom = Math.max(4, Math.min(15, targetMapZoom + (e.deltaY < 0 ? 0.65 : -0.65)));
    saveUiSettings();
    scheduleNextPoll(800);
  } else {
    stepRadarRadius(e.deltaY < 0 ? -1 : 1);
  }
}, { passive: false });

document.getElementById('btnZoomIn').onclick = () => {
  if (viewMode === 'map') { targetMapZoom = Math.min(15, targetMapZoom + 1); saveUiSettings(); scheduleNextPoll(600); }
  else stepRadarRadius(-1);
};
document.getElementById('btnZoomOut').onclick = () => {
  if (viewMode === 'map') { targetMapZoom = Math.max(4, targetMapZoom - 1); saveUiSettings(); scheduleNextPoll(600); }
  else stepRadarRadius(1);
};
document.getElementById('btnAirports').onclick = (e) => {
  showAirports = !showAirports;
  e.target.classList.toggle('active', showAirports);
  saveUiSettings(true);
};
document.getElementById('btnCenterHome').onclick = () => {
  followSelected = false;
  document.getElementById('btnFollow').classList.remove('follow-on');
  document.getElementById('btnFollow').textContent = 'Follow';
  targetMapLat = cfg.lat; targetMapLon = cfg.lon;
  useCameraEase = true;
  scheduleNextPoll(400);
};

function setViewMode(m, persist = true) {
  viewMode = m;
  document.getElementById('btnMapView').classList.toggle('active', m === 'map');
  document.getElementById('btnRadarView').classList.toggle('active', m === 'radar');
  document.getElementById('radarOpacityWrap').style.display = m === 'radar' ? 'inline-flex' : 'none';
  if (persist) { saveUiSettings(true); scheduleNextPoll(400); }
}
document.getElementById('btnMapView').onclick = () => setViewMode('map', true);
document.getElementById('btnRadarView').onclick = () => setViewMode('radar', true);

const opacitySlider = document.getElementById('radarOpacitySlider');
const opacityVal = document.getElementById('radarOpacityVal');
opacitySlider.value = Math.round(radarMapOpacity * 100);
opacityVal.textContent = Math.round(radarMapOpacity * 100) + '%';
opacitySlider.oninput = (e) => {
  const v = Number(e.target.value);
  radarMapOpacity = v / 100;
  opacityVal.textContent = v + '%';
  saveUiSettings();
};

function setLayer(l, persist = true) {
  mapLayer = l;
  ['Dark','Gmaps','Ghyb','Sat'].forEach(k => document.getElementById('btnLayer' + k).classList.toggle('active', k.toLowerCase() === l));
  if (persist) saveUiSettings(true);
}
document.getElementById('btnLayerDark').onclick = () => setLayer('dark', true);
document.getElementById('btnLayerGmaps').onclick = () => setLayer('gmaps', true);
document.getElementById('btnLayerGhyb').onclick = () => setLayer('ghyb', true);
document.getElementById('btnLayerSat').onclick = () => setLayer('sat', true);

document.getElementById('btnCloseDetail').onclick = () => {
  selectedIcao = null; followSelected = false;
  document.getElementById('btnFollow').classList.remove('follow-on');
  document.getElementById('btnFollow').textContent = 'Follow';
  document.getElementById('detailPanel').classList.remove('open');
  renderList();
};
document.getElementById('btnFollow').onclick = (e) => {
  followSelected = !followSelected;
  e.target.classList.toggle('follow-on', followSelected);
  e.target.textContent = followSelected ? 'Following' : 'Follow';
};
document.getElementById('searchBox').oninput = e => { searchFilter = e.target.value.trim(); renderList(); };
document.getElementById('typeFilter').onchange = e => {
  typeFilter = e.target.value;
  autoExpandActive = (typeFilter !== 'all');
  saveUiSettings(true);
  renderList();
  if (autoExpandActive) {
    const matched = Array.from(aircraftMap.values()).filter(a => a.kind === typeFilter);
    if (matched.length === 0) {
      if (viewMode === 'map' && targetMapZoom > 5.0) targetMapZoom = Math.max(4.5, targetMapZoom - 1.2);
      else if (viewMode === 'radar' && cfg.radius < 250) cfg.radius = Math.min(250, cfg.radius + 45);
      scheduleNextPoll(350);
    } else {
      autoExpandActive = false;
    }
  }
};

// Settings Modal
document.getElementById('btnSettings').onclick = () => {
  document.getElementById('cfgName').value = cfg.name;
  document.getElementById('cfgLat').value = cfg.lat.toFixed(4);
  document.getElementById('cfgLon').value = cfg.lon.toFixed(4);
  document.getElementById('cfgRad').value = cfg.radius;
  document.getElementById('settingsModal').classList.add('open');
};
document.getElementById('btnCancelCfg').onclick = () => document.getElementById('settingsModal').classList.remove('open');
function formatUptime(sec) {
  const s = Number(sec || 0);
  const d = Math.floor(s / 86400), h = Math.floor((s % 86400) / 3600), m = Math.floor((s % 3600) / 60);
  return (d ? `${d}d ` : '') + `${h}h ${m}m`;
}
document.getElementById('btnAbout').onclick = async () => {
  document.getElementById('aboutModal').classList.add('open');
  try {
    const res = await fetch('/api/config');
    const d = await res.json();
    if (d.version) document.getElementById('aboutVer').textContent = 'v' + d.version;
    document.getElementById('aboutChip').textContent = d.chip || 'ESP32';
    document.getElementById('aboutWifi').textContent = `${d.ssid || d.mode || '--'} (${d.rssi || 0} dBm)`;
    document.getElementById('aboutHeap').textContent = `${Math.round((d.heap||0)/1024)}K / ${Math.round((d.minHeap||0)/1024)}K`;
    document.getElementById('aboutUptime').textContent = formatUptime(d.uptime);
  } catch (e) {}
};
document.getElementById('btnCloseAbout').onclick = () => document.getElementById('aboutModal').classList.remove('open');
document.getElementById('aboutModal').onclick = (e) => { if (e.target.id === 'aboutModal') e.target.classList.remove('open'); };
document.addEventListener('visibilitychange', () => { if (!document.hidden) scheduleNextPoll(250); });
document.getElementById('btnAutoLoc').onclick = async (e) => {
  e.target.textContent = 'Detecting...';
  try {
    const res = await fetch('/api/geolocate');
    const d = await res.json();
    if (d && d.status === 'success' && typeof d.lat === 'number' && typeof d.lon === 'number') {
      document.getElementById('cfgLat').value = d.lat.toFixed(4);
      document.getElementById('cfgLon').value = d.lon.toFixed(4);
      if (d.city) document.getElementById('cfgName').value = d.city.toUpperCase();
    } else {
      alert('Auto-detect failed. Use "Pick on Map" or enter coordinates manually.');
    }
  } catch (err) {
    alert('Auto-detect unavailable. Use "Pick on Map" instead.');
  }
  e.target.textContent = 'Auto-Detect';
};
document.getElementById('btnPickHome').onclick = () => {
  document.getElementById('settingsModal').classList.remove('open');
  if (viewMode !== 'map') document.getElementById('btnMapView').click();
  pickingHomeOnMap = true;
  canvas.style.cursor = 'crosshair';
  document.getElementById('statsPill').textContent = 'CLICK ON MAP TO SET HOME LOCATION';
};
document.getElementById('btnSaveCfg').onclick = async () => {
  cfg.name = document.getElementById('cfgName').value.trim() || 'HOME BASE';
  cfg.lat = parseFloat(document.getElementById('cfgLat').value) || cfg.lat;
  cfg.lon = parseFloat(document.getElementById('cfgLon').value) || cfg.lon;
  cfg.radius = Math.max(10, Math.min(250, parseInt(document.getElementById('cfgRad').value) || 80));
  targetMapLat = cfg.lat; targetMapLon = cfg.lon;
  radarLat = cfg.lat; radarLon = cfg.lon;
  useCameraEase = true;
  const body = new URLSearchParams({ name: cfg.name, lat: cfg.lat, lon: cfg.lon, radius: cfg.radius });
  try { await fetch('/api/config', { method: 'POST', body }); } catch (e) {}
  document.getElementById('settingsModal').classList.remove('open');
  scheduleNextPoll(350);
};

(async () => {
  await loadConfig();
  animate();
  pollAircraft();
})();
</script>
</body>
</html>)rawliteral";

// -------------------- WI-FI SETUP PORTAL --------------------
const char SETUP_HTML[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8" />
<meta name="viewport" content="width=device-width, initial-scale=1.0" />
<title>ESP32 ADS-B Tracker - Wi-Fi Setup</title>
<style>
  :root { --bg:#080d14; --panel:#0f1723; --border:#233349; --text:#e6eef8; --muted:#849bb5; --accent:#38bdf8; --green:#34d399; --danger:#f87171; }
  * { box-sizing:border-box; margin:0; padding:0; }
  body { background:var(--bg); color:var(--text); font-family:system-ui,-apple-system,Segoe UI,sans-serif; min-height:100vh; display:flex; align-items:center; justify-content:center; padding:18px; }
  .box { width:100%; max-width:430px; background:var(--panel); border:1px solid var(--border); border-radius:14px; padding:22px; display:flex; flex-direction:column; gap:14px; }
  h1 { font-size:1.12rem; color:var(--accent); }
  p { font-size:0.84rem; color:var(--muted); line-height:1.45; }
  label { display:block; font-size:0.78rem; color:var(--muted); margin-bottom:4px; }
  input { width:100%; padding:10px 12px; border-radius:8px; border:1px solid var(--border); background:#09101a; color:#fff; font-size:0.9rem; }
  .nets { max-height:160px; overflow-y:auto; border:1px solid var(--border); border-radius:8px; background:#09101a; }
  .net { display:flex; justify-content:space-between; padding:8px 11px; border-bottom:1px solid rgba(35,51,73,0.5); cursor:pointer; font-size:0.84rem; }
  .net:hover { background:rgba(56,189,248,0.1); }
  .btn { padding:10px 14px; border-radius:8px; border:none; font-weight:600; font-size:0.88rem; cursor:pointer; text-align:center; text-decoration:none; }
  .btn-primary { background:var(--accent); color:#04101a; }
  .btn-sec { background:transparent; border:1px solid var(--border); color:var(--text); }
  .btn-danger { background:transparent; border:1px solid rgba(248,113,113,0.45); color:var(--danger); font-size:0.8rem; }
  .row { display:flex; gap:8px; } .row > * { flex:1; }
  .msg { font-size:0.84rem; padding:10px; border-radius:8px; display:none; }
  .msg.ok { display:block; background:rgba(52,211,153,0.12); border:1px solid var(--green); color:var(--green); }
</style>
</head>
<body>
<div class="box">
  <h1>ESP32 ADS-B Tracker &mdash; Wi-Fi Setup</h1>
  <p>Connect your ESP32 to a 2.4 GHz Wi-Fi network with internet access. Once connected, open <b>http://esp32-adsb.local</b>.</p>
  <div>
    <label>Nearby 2.4 GHz Networks (tap to select)</label>
    <div class="nets" id="netList"><div class="net"><span>Scanning...</span></div></div>
  </div>
  <div><label>Wi-Fi SSID</label><input id="ssid" type="text" placeholder="Enter Wi-Fi SSID" /></div>
  <div><label>Wi-Fi Password</label><input id="pass" type="password" placeholder="Enter Wi-Fi Password" /></div>
  <div class="msg" id="msg"></div>
  <button class="btn btn-primary" id="saveBtn">Save &amp; Connect</button>
  <div class="row">
    <a class="btn btn-sec" href="/tracker">Back to Tracker</a>
    <button class="btn btn-danger" id="forgetBtn">Forget Wi-Fi</button>
  </div>
</div>
<script>
function esc(s){return String(s).replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));}
async function scan() {
  try {
    const res = await fetch('/api/wifi/scan');
    const list = await res.json();
    const seen = new Set();
    const uniq = list.sort((a,b)=>b.rssi-a.rssi).filter(x => x.ssid && !seen.has(x.ssid) && seen.add(x.ssid));
    document.getElementById('netList').innerHTML = uniq.map(x => `<div class="net" data-s="${esc(x.ssid)}"><span>${esc(x.ssid)}</span><span style="color:var(--muted)">${x.rssi} dBm</span></div>`).join('') || '<div class="net"><span>No networks found</span></div>';
    document.querySelectorAll('.net[data-s]').forEach(el => { el.onclick = () => { document.getElementById('ssid').value = el.getAttribute('data-s'); document.getElementById('pass').focus(); }; });
  } catch (e) {}
}
scan();
document.getElementById('saveBtn').onclick = async () => {
  const ssid = document.getElementById('ssid').value.trim(), pass = document.getElementById('pass').value;
  if (!ssid) return;
  const m = document.getElementById('msg'); m.className = 'msg ok'; m.textContent = 'Saving and rebooting onto "' + ssid + '"...';
  try { await fetch('/api/wifi', { method:'POST', body: new URLSearchParams({ ssid, pass }) }); } catch (e) {}
};
document.getElementById('forgetBtn').onclick = async () => {
  if (!confirm('Clear saved Wi-Fi and reboot into ESP32-ADSB-Setup hotspot?')) return;
  try { await fetch('/api/wifi/forget', { method:'POST' }); } catch (e) {}
  const m = document.getElementById('msg'); m.className = 'msg ok'; m.textContent = 'Cleared! Rebooting into ESP32-ADSB-Setup...';
};
</script>
</body>
</html>)rawliteral";
