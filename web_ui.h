#pragma once
#include <Arduino.h>

const char MANIFEST_JSON[] PROGMEM = R"rawliteral({
  "name": "ESP32-S3 16x16 LED Studio",
  "short_name": "Matrix16",
  "start_url": "/",
  "display": "standalone",
  "background_color": "#060913",
  "theme_color": "#00e5ff",
  "icons": [{
    "src": "/icon.svg",
    "sizes": "any",
    "type": "image/svg+xml"
  }]
})rawliteral";

const char ICON_SVG[] PROGMEM = R"rawliteral(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 64 64">
<rect width="64" height="64" rx="14" fill="#070b14"/>
<rect x="10" y="10" width="10" height="10" rx="2" fill="#ff2a55"/>
<rect x="27" y="10" width="10" height="10" rx="2" fill="#00e5ff"/>
<rect x="44" y="10" width="10" height="10" rx="2" fill="#00e676"/>
<rect x="10" y="27" width="10" height="10" rx="2" fill="#ffb000"/>
<rect x="27" y="27" width="10" height="10" rx="2" fill="#d400ff"/>
<rect x="44" y="27" width="10" height="10" rx="2" fill="#00e5ff"/>
<rect x="10" y="44" width="10" height="10" rx="2" fill="#00e676"/>
<rect x="27" y="44" width="10" height="10" rx="2" fill="#ffb000"/>
<rect x="44" y="44" width="10" height="10" rx="2" fill="#ff2a55"/>
</svg>)rawliteral";

const char INDEX_HTML[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no">
<meta name="theme-color" content="#060913">
<meta name="apple-mobile-web-app-capable" content="yes">
<link rel="manifest" href="/manifest.json">
<link rel="icon" href="/icon.svg" type="image/svg+xml">
<title>Matrix 16×16 Studio</title>
<style>
:root{
  --bg:#060913;--card:rgba(14,22,40,0.84);--card2:rgba(24,36,64,0.88);
  --line:rgba(148,163,184,0.16);--text:#f1f5f9;--muted:#94a3b8;
  --acc:#00e5ff;--acc2:#a855f7;--ok:#10b981;--bad:#ef4444;--warn:#f59e0b;
}
*{box-sizing:border-box;-webkit-tap-highlight-color:transparent;user-select:none;}
input,textarea{user-select:text;}
html,body{margin:0;padding:0;background:var(--bg);color:var(--text);font-family:-apple-system,BlinkMacSystemFont,"Segoe UI",Roboto,Inter,Arial,sans-serif;min-height:100vh;overflow-x:hidden;}
body::before{
  content:"";position:fixed;inset:0;pointer-events:none;z-index:0;
  background:
    radial-gradient(620px 420px at 10% 0%, rgba(0,229,255,0.14), transparent 64%),
    radial-gradient(560px 420px at 90% 10%, rgba(168,85,247,0.13), transparent 64%),
    radial-gradient(600px 480px at 50% 100%, rgba(16,185,129,0.08), transparent 65%);
}
.app{position:relative;z-index:1;max-width:1100px;margin:0 auto;padding:12px 12px 32px;}
@media(min-width:860px){.app{padding:18px 20px 36px;}}

.top{display:flex;align-items:center;justify-content:space-between;gap:10px;margin-bottom:12px;flex-wrap:wrap;}
.brand{display:flex;align-items:center;gap:10px;}
.logo{width:38px;height:38px;border-radius:11px;background:linear-gradient(135deg,var(--acc),var(--acc2));display:grid;place-items:center;font-weight:900;font-size:13px;color:#050811;box-shadow:0 0 20px rgba(0,229,255,0.35);}
.brand h1{margin:0;font-size:17px;letter-spacing:-.02em;}
.sub{font-size:11.5px;color:var(--muted);display:flex;align-items:center;gap:6px;margin-top:2px;}
.dot{width:8px;height:8px;border-radius:50%;background:var(--ok);box-shadow:0 0 9px var(--ok);}
.dot.off{background:var(--bad);box-shadow:0 0 9px var(--bad);}
.top-r{display:flex;align-items:center;gap:7px;flex-wrap:wrap;}
.pill{background:var(--card);border:1px solid var(--line);border-radius:999px;padding:6px 10px;font-size:11.5px;color:var(--muted);white-space:nowrap;}
.pill b{color:var(--text);}
.pwr{border:1px solid var(--line);border-radius:999px;padding:7px 14px;font-size:12.5px;font-weight:800;cursor:pointer;color:#041014;background:linear-gradient(135deg,#10b981,#34d399);box-shadow:0 4px 16px rgba(16,185,129,0.3);}
.pwr.off{background:rgba(30,41,59,0.9);color:var(--muted);box-shadow:none;}

.layout{display:grid;grid-template-columns:1fr;gap:14px;}
@media(min-width:880px){.layout{grid-template-columns:360px 1fr;align-items:start;}}
.card{background:var(--card);backdrop-filter:blur(14px);-webkit-backdrop-filter:blur(14px);border:1px solid var(--line);border-radius:18px;padding:14px;margin-bottom:12px;box-shadow:0 10px 28px rgba(0,0,0,0.32);}
.chd{display:flex;align-items:center;justify-content:space-between;gap:8px;margin-bottom:10px;}
.ctitle{margin:0;font-size:12px;font-weight:800;text-transform:uppercase;letter-spacing:.08em;color:#cbd5e1;}
.hint{font-size:11.5px;color:var(--muted);}

.mirror-box{background:#03050b;border:1px solid rgba(148,163,184,0.2);border-radius:14px;padding:8px;display:flex;justify-content:center;align-items:center;position:relative;}
canvas#matCanvas{width:100%;max-width:320px;aspect-ratio:1/1;display:block;border-radius:8px;touch-action:none;cursor:crosshair;}
.over-banner{position:absolute;inset:0;background:rgba(6,9,19,0.78);backdrop-filter:blur(4px);border-radius:14px;display:none;flex-direction:column;align-items:center;justify-content:center;gap:8px;text-align:center;padding:14px;}
.over-banner.show{display:flex;}
.over-banner h2{margin:0;color:#ff4d6d;font-size:24px;letter-spacing:.04em;}
.mirror-meta{display:flex;justify-content:space-between;gap:8px;margin-top:8px;font-size:11.5px;color:var(--muted);}

/* 6 Compact Tabs */
.tabs{display:grid;grid-template-columns:repeat(6,1fr);gap:5px;margin-bottom:12px;}
.tab{border:1px solid var(--line);background:rgba(10,15,28,0.72);color:var(--muted);border-radius:11px;padding:8px 2px;font-size:10.5px;font-weight:700;text-align:center;cursor:pointer;transition:.15s;}
.tab i{display:block;font-style:normal;font-size:15px;margin-bottom:2px;}
.tab.active{color:#fff;background:linear-gradient(135deg,rgba(0,229,255,0.22),rgba(168,85,247,0.22));border-color:rgba(0,229,255,0.65);box-shadow:0 0 14px rgba(0,229,255,0.18);}
.pane{display:none;}
.pane.active{display:block;}

.grid-3{display:grid;grid-template-columns:repeat(3,1fr);gap:7px;}
.grid-2{display:grid;grid-template-columns:repeat(2,1fr);gap:8px;}
.grid-4{display:grid;grid-template-columns:repeat(4,1fr);gap:6px;}
.chip{border:1px solid var(--line);background:rgba(9,14,26,0.7);color:#cbd5e1;border-radius:11px;padding:9px 6px;font-size:11.5px;font-weight:700;text-align:center;cursor:pointer;transition:.14s;}
.chip small{display:block;font-size:9.5px;color:var(--muted);font-weight:500;margin-top:2px;}
.chip.active{color:#fff;background:rgba(0,229,255,0.18);border-color:var(--acc);box-shadow:0 0 14px rgba(0,229,255,0.2);}
.chip:active{transform:scale(0.96);}

.btn{border:1px solid var(--line);background:var(--card2);color:var(--text);border-radius:11px;padding:10px 12px;font-size:12.5px;font-weight:700;cursor:pointer;transition:.14s;display:inline-flex;align-items:center;justify-content:center;gap:6px;}
.btn:active{transform:scale(0.95);}
.btn.pri{background:linear-gradient(135deg,var(--acc),#0ea5e9);color:#04121b;border-color:transparent;}
.btn.pur{background:linear-gradient(135deg,#a855f7,#ec4899);color:#fff;border-color:transparent;}
.btn.grn{background:linear-gradient(135deg,#10b981,#059669);color:#fff;border-color:transparent;}
.btn.red{background:linear-gradient(135deg,#ef4444,#dc2626);color:#fff;border-color:transparent;}
.btn.sm{padding:7px 9px;font-size:11.5px;border-radius:9px;}

.scores{display:grid;grid-template-columns:repeat(3,1fr);gap:7px;margin-bottom:10px;}
.sc{background:rgba(7,11,22,0.75);border:1px solid var(--line);border-radius:11px;padding:8px 10px;text-align:center;}
.sc .k{font-size:10px;color:var(--muted);}
.sc .v{font-size:18px;font-weight:900;color:#fff;font-variant-numeric:tabular-nums;}

.arcade{display:flex;align-items:center;justify-content:space-between;gap:12px;flex-wrap:wrap;margin-top:8px;padding:10px;background:rgba(5,9,18,0.65);border:1px solid var(--line);border-radius:15px;}
.dpad{display:grid;grid-template-columns:repeat(3,54px);grid-template-rows:repeat(3,50px);gap:5px;margin:0 auto;}
.pad-btn{border:1px solid rgba(148,163,184,0.24);background:rgba(30,41,59,0.92);color:#fff;border-radius:12px;font-size:20px;font-weight:800;display:grid;place-items:center;cursor:pointer;touch-action:manipulation;}
.pad-btn:active,.pad-btn.dn{background:var(--acc);color:#050b14;transform:scale(0.93);}
.ab-col{display:flex;flex-direction:column;gap:8px;align-items:center;margin:0 auto;}
.ab-row{display:flex;gap:10px;}
.act-btn{width:64px;height:64px;border-radius:50%;border:2px solid rgba(255,255,255,0.25);font-size:14px;font-weight:900;color:#fff;cursor:pointer;touch-action:manipulation;display:flex;flex-direction:column;align-items:center;justify-content:center;line-height:1.1;}
.act-btn small{font-size:9px;font-weight:600;opacity:.85;}
.act-a{background:linear-gradient(135deg,#ef4444,#ec4899);box-shadow:0 4px 16px rgba(239,68,68,0.35);}
.act-b{background:linear-gradient(135deg,#3b82f6,#6366f1);box-shadow:0 4px 16px rgba(59,130,246,0.35);}

.grp{margin-bottom:11px;}
.grp:last-child{margin-bottom:0;}
.lrow{display:flex;justify-content:space-between;align-items:center;font-size:12px;font-weight:700;color:#cbd5e1;margin-bottom:5px;}
.lrow span:last-child{color:#fff;font-variant-numeric:tabular-nums;}
input[type=range]{-webkit-appearance:none;appearance:none;width:100%;height:7px;border-radius:999px;background:rgba(148,163,184,0.22);outline:none;}
input[type=range]::-webkit-slider-thumb{-webkit-appearance:none;width:20px;height:20px;border-radius:50%;background:#fff;border:3px solid var(--acc);cursor:pointer;}
input[type=text],input[type=file]{width:100%;background:rgba(6,10,20,0.8);border:1px solid var(--line);border-radius:10px;padding:9px 11px;color:#fff;font-size:13px;font-weight:600;outline:none;}
input[type=color]{width:40px;height:34px;border:1px solid var(--line);border-radius:9px;background:transparent;padding:2px;cursor:pointer;}
.swatches{display:flex;gap:7px;flex-wrap:wrap;align-items:center;}
.sw{width:28px;height:28px;border-radius:50%;border:2px solid rgba(255,255,255,0.22);cursor:pointer;}
.sw.active{border-color:#fff;box-shadow:0 0 0 2px var(--bg),0 0 0 4px #fff;}
.tog{display:flex;align-items:center;justify-content:space-between;gap:8px;background:rgba(8,13,25,0.7);border:1px solid var(--line);border-radius:11px;padding:9px 10px;cursor:pointer;font-size:11.5px;font-weight:600;color:#cbd5e1;}
.swi{width:32px;height:18px;border-radius:999px;background:rgba(148,163,184,0.28);position:relative;flex-shrink:0;transition:.18s;}
.swi::after{content:"";position:absolute;top:2px;left:2px;width:14px;height:14px;border-radius:50%;background:#fff;transition:.18s;}
.tog.on .swi{background:var(--acc);}
.tog.on .swi::after{transform:translateX(14px);}

.prog{height:10px;border-radius:999px;background:rgba(148,163,184,0.16);overflow:hidden;margin-top:8px;}
.prog>div{height:100%;width:0;background:linear-gradient(90deg,var(--acc),#a855f7);transition:width .15s;}
.p2bar{display:none;margin-top:8px;gap:8px;align-items:center;justify-content:center;padding:8px;background:rgba(239,68,68,0.12);border:1px solid rgba(239,68,68,0.35);border-radius:11px;}
.p2bar.show{display:flex;}
.wx-hero{display:grid;grid-template-columns:1fr 1fr;gap:10px;margin-bottom:12px;}
.wx-box{background:rgba(6,11,22,0.76);border:1px solid var(--line);border-radius:14px;padding:12px;text-align:center;}
.wx-box .lbl{font-size:11px;color:var(--muted);}
.wx-box .big{font-size:32px;font-weight:900;line-height:1.15;margin-top:3px;font-variant-numeric:tabular-nums;}
.toast{position:fixed;top:14px;left:50%;transform:translateX(-50%) translateY(-20px);opacity:0;pointer-events:none;z-index:80;background:#0f172a;border:1px solid rgba(0,229,255,0.55);color:#fff;padding:8px 16px;border-radius:999px;font-size:12.5px;font-weight:700;transition:.22s;}
.toast.show{opacity:1;transform:translateX(-50%) translateY(0);}
.note{padding:8px 10px;border-radius:10px;background:rgba(245,158,11,0.12);border:1px solid rgba(245,158,11,0.35);font-size:11.5px;color:#fcd34d;margin-top:8px;line-height:1.45;}
</style>
</head>
<body>
<div class="toast" id="toast">Saved!</div>

<div class="app">
  <header class="top">
    <div class="brand">
      <div class="logo">16²</div>
      <div>
        <h1>Matrix 16×16 Studio</h1>
        <div class="sub">
          <span class="dot" id="wsDot"></span>
          <span id="wsTxt">Connecting...</span>
          <span id="netBadge"></span>
        </div>
      </div>
    </div>
    <div class="top-r">
      <div class="pill" id="roomPill" style="display:none">🌡 <b id="rmT">--°</b> · 💧 <b id="rmH">--%</b></div>
      <div class="pill">Load <b id="maPill">0 mA</b></div>
      <button class="pwr" id="pwrBtn" onclick="sendAct('togglePower')">⏻ ON</button>
    </div>
  </header>

  <div class="layout">
    <!-- LEFT: LIVE 16x16 MIRROR -->
    <div>
      <section class="card">
        <div class="chd">
          <h2 class="ctitle">Live 16×16 Display</h2>
          <span class="hint" id="canvasHint">Tap / Swipe</span>
        </div>
        <div class="mirror-box">
          <canvas id="matCanvas" width="320" height="320"></canvas>
          <div class="over-banner" id="overBanner">
            <h2>GAME OVER</h2>
            <div class="hint" id="overScore">Score: 0</div>
            <button class="btn pri" onclick="gBtn('S')">↻ Play Again</button>
          </div>
        </div>
        <div class="mirror-meta">
          <span id="modeInfo">Mode: Vibes</span>
          <span id="sleepBadge"></span>
        </div>
      </section>

      <section class="card">
        <div class="grp">
          <div class="lrow"><span>Global Brightness</span><span id="briLbl">65 / 255</span></div>
          <input type="range" id="briRange" min="5" max="255" value="65">
        </div>
      </section>
    </div>

    <!-- RIGHT: CONTROL DECK -->
    <div>
      <div class="tabs">
        <button class="tab" data-t="game" onclick="setMode('game')"><i>🎮</i>Games</button>
        <button class="tab active" data-t="anim" onclick="setTab('anim')"><i>✨</i>Vibes</button>
        <button class="tab" data-t="music" onclick="setMode('music')"><i>🎵</i>Music</button>
        <button class="tab" data-t="info" onclick="setMode('info')"><i>🕐</i>Clock</button>
        <button class="tab" data-t="draw" onclick="setMode('draw')"><i>🎨</i>Draw</button>
        <button class="tab" data-t="setup" onclick="setTab('setup')"><i>⚙️</i>Setup</button>
      </div>

      <!-- 1. GAMES -->
      <div class="pane" id="pane-game">
        <section class="card">
          <div class="chd"><h2 class="ctitle">Arcade Games (6)</h2><span class="hint">Keys: Arrows / Space / Enter</span></div>
          <div class="grid-3" id="gameGrid" style="margin-bottom:10px;">
            <div class="chip active" data-g="0" onclick="pickGame(0)">🐍 Snake<small>Classic</small></div>
            <div class="chip" data-g="1" onclick="pickGame(1)">🧱 Tetris<small>Next + Lvl</small></div>
            <div class="chip" data-g="2" onclick="pickGame(2)">🏓 Breakout<small>Bricks</small></div>
            <div class="chip" data-g="3" onclick="pickGame(3)">⚡ Pong<small>1P / 2P</small></div>
            <div class="chip" data-g="4" onclick="pickGame(4)">🚀 Shooter<small>Waves</small></div>
            <div class="chip" data-g="5" onclick="pickGame(5)">🐤 Flappy<small>Tap Fly</small></div>
          </div>
          <div class="scores">
            <div class="sc"><div class="k">SCORE</div><div class="v" id="scVal">0</div></div>
            <div class="sc"><div class="k">BEST</div><div class="v" id="hiVal">0</div></div>
            <div class="sc"><div class="k">LEVEL</div><div class="v" id="lvlVal">1</div></div>
          </div>
          <div class="arcade">
            <div class="dpad">
              <div></div><button class="pad-btn" data-b="U">▲</button><div></div>
              <button class="pad-btn" data-b="L" data-rep="1">◀</button>
              <button class="pad-btn" style="font-size:12px;" onclick="gBtn('S')">↻</button>
              <button class="pad-btn" data-b="R" data-rep="1">▶</button>
              <div></div><button class="pad-btn" data-b="D" data-rep="1">▼</button><div></div>
            </div>
            <div class="ab-col">
              <div class="ab-row">
                <button class="act-btn act-b" data-b="B">B<small>Drop</small></button>
                <button class="act-btn act-a" data-b="A">A<small>Action</small></button>
              </div>
              <div style="display:flex;gap:7px;">
                <button class="btn sm" onclick="gBtn('S')">Restart</button>
                <button class="btn sm" onclick="sendAct('togglePause')" id="pauseBtn">Pause</button>
              </div>
            </div>
          </div>
          <div class="p2bar" id="p2Bar">
            <span class="hint" style="color:#fda4af;font-weight:700;">P2 (A / D):</span>
            <button class="btn sm" data-b="2L" data-rep="1">◀ P2</button>
            <button class="btn sm" data-b="2R" data-rep="1">P2 ▶</button>
          </div>
          <div class="grid-3" style="margin-top:10px;">
            <div class="tog on" id="togWrap" onclick="tog('snakeWrap')"><span>Wrap</span><div class="swi"></div></div>
            <div class="tog" id="togAutoFire" onclick="tog('autoFire')"><span>AutoFire</span><div class="swi"></div></div>
            <div class="tog" id="togPong2p" onclick="tog('pong2P')"><span>Pong 2P</span><div class="swi"></div></div>
          </div>
        </section>
      </div>

      <!-- 2. VIBES (15 ANIMATIONS + MOOD LIGHT) -->
      <div class="pane active" id="pane-anim">
        <section class="card">
          <div class="chd"><h2 class="ctitle">Aesthetic Animations (17)</h2><span class="hint">RMT5 + DMA</span></div>
          <div class="grid-3" id="animGrid" style="margin-bottom:10px;">
            <div class="chip active" data-a="0" onclick="pickAnim(0)">🌋 Plasma<small>Lava</small></div>
            <div class="chip" data-a="1" onclick="pickAnim(1)">🔥 Fire<small>Embers</small></div>
            <div class="chip" data-a="2" onclick="pickAnim(2)">💻 Matrix<small>Rain</small></div>
            <div class="chip" data-a="3" onclick="pickAnim(3)">🌌 Aurora<small>Lights</small></div>
            <div class="chip" data-a="4" onclick="pickAnim(4)">🌧 Drizzle<small>Neon</small></div>
            <div class="chip" data-a="5" onclick="pickAnim(5)">🫧 Breathe<small>Calm</small></div>
            <div class="chip" data-a="6" onclick="pickAnim(6)">🚀 Stars<small>Warp</small></div>
            <div class="chip" data-a="7" onclick="pickAnim(7)">✨ Fireflies<small>Glow</small></div>
            <div class="chip" data-a="8" onclick="pickAnim(8)">🔮 Kaleido<small>Mandala</small></div>
            <div class="chip" data-a="9" onclick="pickAnim(9)">🌈 Rainbow<small>Wave</small></div>
            <div class="chip" data-a="10" onclick="pickAnim(10)">❤️ Heart<small>Blink</small></div>
            <div class="chip" data-a="11" onclick="pickAnim(11)">👀 Eyes<small>Blink</small></div>
            <div class="chip" data-a="12" onclick="pickAnim(12)">🎆 Fireworks<small>Bursts</small></div>
            <div class="chip" data-a="13" onclick="pickAnim(13)">🧊 Neon DVD<small>Bounce</small></div>
            <div class="chip" data-a="14" onclick="pickAnim(14)">🌊 Ocean<small>Waves</small></div>
            <div class="chip" data-a="15" onclick="pickAnim(15)">🌅 Gold Drop<small>4D Ripple</small></div>
            <div class="chip" data-a="16" onclick="pickAnim(16)">💧 Zen Drop<small>4A Ripple</small></div>
          </div>
          <div class="grid-3" id="palGrid" style="margin-bottom:10px;">
            <div class="chip active" data-p="0" onclick="setK('palette',0)">Rainbow</div>
            <div class="chip" data-p="1" onclick="setK('palette',1)">Ocean</div>
            <div class="chip" data-p="2" onclick="setK('palette',2)">Lava</div>
            <div class="chip" data-p="3" onclick="setK('palette',3)">Forest</div>
            <div class="chip" data-p="4" onclick="setK('palette',4)">Cyber</div>
            <div class="chip" data-p="5" onclick="setK('palette',5)">Sunset</div>
          </div>
          <div class="grp">
            <div class="lrow"><span>Speed</span><span id="spdLbl">50</span></div>
            <input type="range" id="spdRange" min="10" max="100" value="50">
          </div>
          <div class="tog" id="togCycle" onclick="tog('autoCycle')"><span>Auto-Cycle Playlist (every 20s)</span><div class="swi"></div></div>
        </section>

        <section class="card">
          <div class="chd"><h2 class="ctitle">🌙 Background Mood Light</h2><span class="hint">Ambient Lamp</span></div>
          <div class="grid-4" id="moodStyleGrid" style="margin-bottom:10px;">
            <div class="chip active" data-ms="0" onclick="setK('moodStyle',0)">Solid</div>
            <div class="chip" data-ms="1" onclick="setK('moodStyle',1)">Gradient</div>
            <div class="chip" data-ms="2" onclick="setK('moodStyle',2)">Radial</div>
            <div class="chip" data-ms="3" onclick="setK('moodStyle',3)">Candle</div>
          </div>
          <div class="grid-2 grp">
            <div><div class="lrow"><span>Color A</span><span id="colALbl">#FF7B00</span></div><input type="color" id="colAPick" value="#ff7b00" style="width:100%;height:34px;"></div>
            <div><div class="lrow"><span>Color B</span><span id="colBLbl">#6E00FF</span></div><input type="color" id="colBPick" value="#6e00ff" style="width:100%;height:34px;"></div>
          </div>
          <div class="grid-3" style="margin-bottom:10px;">
            <button class="btn sm" onclick="moodPreset('FF8C24','3A0CA3',1)">🌅 Sunset</button>
            <button class="btn sm" onclick="moodPreset('00E5FF','2B097F',1)">💠 Cyber</button>
            <button class="btn sm" onclick="moodPreset('FF4D8D','5B189A',2)">🌸 Sakura</button>
            <button class="btn sm" onclick="moodPreset('0066FF','00E5A3',1)">🌊 Ocean</button>
            <button class="btn sm" onclick="moodPreset('FF9E44','FF5500',3)">🕯 Candle</button>
            <button class="btn sm" onclick="moodPreset('FFD4A3','FFEBD6',0)">📖 2700K</button>
          </div>
          <div class="grid-4">
            <button class="btn sm" onclick="setK('sleepMin',0)">Timer Off</button>
            <button class="btn sm" onclick="setK('sleepMin',15)">15m</button>
            <button class="btn sm" onclick="setK('sleepMin',30)">30m</button>
            <button class="btn sm" onclick="setK('sleepMin',60)">60m</button>
          </div>
        </section>
      </div>

      <!-- 3. LIVE MUSIC SYNC -->
      <div class="pane" id="pane-music">
        <section class="card">
          <div class="chd"><h2 class="ctitle">Live Music Sync (16-Band FFT)</h2><span class="hint" id="musStat">Idle</span></div>
          <div class="grid-3" id="musStyleGrid" style="margin-bottom:12px;">
            <div class="chip active" data-mu="0" onclick="setK('musicStyle',0)">Bars<small>EQ</small></div>
            <div class="chip" data-mu="1" onclick="setK('musicStyle',1)">Wave<small>Mirror</small></div>
            <div class="chip" data-mu="2" onclick="setK('musicStyle',2)">Pulse<small>Bass</small></div>
            <div class="chip" data-mu="3" onclick="setK('musicStyle',3)">Fire<small>EQ</small></div>
            <div class="chip" data-mu="4" onclick="setK('musicStyle',4)">🌅 Gold Drop<small>4D Voice</small></div>
            <div class="chip" data-mu="5" onclick="setK('musicStyle',5)">💧 Zen Drop<small>4A Voice</small></div>
          </div>

          <div class="grp">
            <div class="lrow"><span>1. Play Any Song (MP3/WAV/M4A) — No Mic Permission!</span></div>
            <input type="file" id="songInput" accept="audio/*">
            <audio id="audioEl" controls style="width:100%;margin-top:8px;height:36px;"></audio>
          </div>

          <div class="grid-2 grp">
            <button class="btn grn" id="micBtn" onclick="toggleMic()">🎙 Start Room Mic</button>
            <button class="btn pur" id="bpmBtn" onclick="tapBpm()">🥁 Tap Beat (<span id="bpmLbl">—</span>)</button>
          </div>
          <button class="btn sm red" id="stopMusBtn" style="width:100%;display:none;" onclick="stopAllMusic()">■ Stop Music Stream</button>

          <div class="grp" style="margin-top:11px;">
            <div class="lrow"><span>Sensitivity / Gain</span><span id="gainLbl">1.6×</span></div>
            <input type="range" id="gainRange" min="5" max="35" value="16">
          </div>
          <div class="note" id="micNote">
            <b>Tip:</b> Song Player aur Tap-to-Beat seedhe <code>http://</code> par kaam karte hain! Room Mic agar browser block kare (HTTPS requirement), toh Chrome me <code>chrome://flags/#unsafely-treat-insecure-origin-as-secure</code> me ye URL add kar dein.
          </div>
        </section>
      </div>

      <!-- 4. CLOCK & ROOM DHT11 WEATHER -->
      <div class="pane" id="pane-info">
        <section class="card">
          <div class="chd"><h2 class="ctitle">Room Climate (DHT11) &amp; Clock</h2><span class="hint" id="wxStatus">Waiting...</span></div>
          <div class="wx-hero">
            <div class="wx-box"><div class="lbl">ROOM TEMP</div><div class="big" id="wxTemp" style="color:#00e5ff">--°C</div></div>
            <div class="wx-box"><div class="lbl">HUMIDITY</div><div class="big" id="wxHum" style="color:#38bdf8">--%</div></div>
          </div>

          <div class="grid-4" id="infoStyleGrid" style="margin-bottom:8px;">
            <div class="chip active" data-in="0" onclick="setK('infoStyle',0)">Auto<small>Carousel</small></div>
            <div class="chip" data-in="1" onclick="setK('infoStyle',1)">Clock<small>HH:MM</small></div>
            <div class="chip" data-in="2" onclick="setK('infoStyle',2)">Dual<small>T + H</small></div>
            <div class="chip" data-in="3" onclick="setK('infoStyle',3)">Big<small>T / H</small></div>
          </div>
          <div class="grp" style="margin-bottom:12px;">
            <div class="lrow"><span>♥ Heart Breath Speed (Pixel Step)</span><span id="heartSpdLbl">50</span></div>
            <div style="display:flex;gap:8px;align-items:center;">
              <input type="range" id="heartSpdRange" min="10" max="100" value="50" style="flex:1;">
              <button class="btn sm pur" id="heartOnlyBtn" onclick="setK('infoStyle',4)">♥ Heart</button>
            </div>
          </div>

          <div class="grid-2 grp">
            <div class="tog on" id="tog24h" onclick="tog('clock24h')"><span>24-Hour Clock</span><div class="swi"></div></div>
            <button class="btn pri sm" onclick="syncPhoneTime()">⏱ Sync Time from Phone</button>
          </div>

          <div class="grp">
            <div class="lrow"><span>DHT11 ESP URL</span><span class="hint">Auto-polls every 15s (IP cached)</span></div>
            <div style="display:flex;gap:7px;">
              <input type="text" id="wxUrlIn" maxlength="90" placeholder="http://home-weather.local/data">
              <button class="btn sm" onclick="saveWxUrl()">Apply</button>
            </div>
          </div>
          <div class="hint" id="clkTxt">ESP Time: —</div>
        </section>
      </div>

      <!-- 5. DRAW & TEXT -->
      <div class="pane" id="pane-draw">
        <section class="card">
          <div class="chd"><h2 class="ctitle">Live Pixel Art Painter</h2><span class="hint">Draw on left canvas!</span></div>
          <div class="swatches grp" id="drawSwatches">
            <div class="sw active" data-c="00E5FF" style="background:#00E5FF"></div>
            <div class="sw" data-c="FF2A55" style="background:#FF2A55"></div>
            <div class="sw" data-c="00E676" style="background:#00E676"></div>
            <div class="sw" data-c="FFD000" style="background:#FFD000"></div>
            <div class="sw" data-c="A855F7" style="background:#A855F7"></div>
            <div class="sw" data-c="FF7B00" style="background:#FF7B00"></div>
            <div class="sw" data-c="FFFFFF" style="background:#FFFFFF"></div>
            <input type="color" id="brushPick" value="#00e5ff">
            <button class="btn sm" id="eraserBtn" onclick="toggleEraser()">Eraser</button>
          </div>
          <div class="grid-3" style="margin-bottom:10px;">
            <button class="btn sm" onclick="wsSend('fill:'+brushHex())">Fill</button>
            <button class="btn sm" onclick="wsSend('clear')">Clear</button>
            <button class="btn sm pri" onclick="sendAct('saveDraw')">★ Save Art</button>
          </div>
          <div class="grid-3">
            <button class="btn sm" onclick="wsSend('preset:0')">❤️ Heart</button>
            <button class="btn sm" onclick="wsSend('preset:1')">😊 Smiley</button>
            <button class="btn sm" onclick="wsSend('preset:2')">👾 Alien</button>
            <button class="btn sm" onclick="wsSend('preset:3')">⭐ Star</button>
            <button class="btn sm" onclick="wsSend('preset:4')">🎵 Music</button>
            <button class="btn sm" onclick="wsSend('preset:5')">🚀 Rocket</button>
          </div>
        </section>

        <section class="card">
          <div class="chd"><h2 class="ctitle">Scrolling Text Banner</h2><span class="hint">5×7 Font</span></div>
          <div class="grp"><input type="text" id="marqText" maxlength="60" value="HELLO S3 MATRIX!"></div>
          <div class="grid-2 grp">
            <div style="display:flex;align-items:center;gap:8px;"><span class="hint">Text</span><input type="color" id="txtFg" value="#00e5ff"></div>
            <div style="display:flex;align-items:center;gap:8px;"><span class="hint">BG</span><input type="color" id="txtBg" value="#000000"></div>
          </div>
          <button class="btn pur" style="width:100%;" onclick="applyText()">▶ Show Scrolling Text</button>
        </section>
      </div>

      <!-- 6. SETUP (CALIBRATION + WIFI + WEB OTA) -->
      <div class="pane" id="pane-setup">
        <section class="card">
          <div class="chd"><h2 class="ctitle">16×16 Orientation &amp; Power</h2><span class="hint">Match wiring</span></div>
          <div class="grid-2" style="margin-bottom:10px;">
            <div class="tog on" id="togSerp" onclick="tog('serpentine')"><span>Serpentine</span><div class="swi"></div></div>
            <div class="tog" id="togCalib" onclick="setMode('calib')"><span>Test Arrow (↑)</span><div class="swi"></div></div>
            <div class="tog" id="togFx" onclick="tog('flipX')"><span>Flip X</span><div class="swi"></div></div>
            <div class="tog" id="togFy" onclick="tog('flipY')"><span>Flip Y</span><div class="swi"></div></div>
          </div>
          <div class="grid-4" id="rotGrid" style="margin-bottom:10px;">
            <div class="chip active" data-r="0" onclick="setK('rotation',0)">0°</div>
            <div class="chip" data-r="1" onclick="setK('rotation',1)">90°</div>
            <div class="chip" data-r="2" onclick="setK('rotation',2)">180°</div>
            <div class="chip" data-r="3" onclick="setK('rotation',3)">270°</div>
          </div>
          <div class="grp">
            <div class="lrow"><span>Human-Eye Color Profile</span><span class="hint">Perceptual Gamma</span></div>
            <div class="grid-4" id="cProfGrid">
              <div class="chip active" data-cp="0" onclick="setK('colorProfile',0)">Natural<small>γ2.2</small></div>
              <div class="chip" data-cp="1" onclick="setK('colorProfile',1)">Vivid<small>γ2.0</small></div>
              <div class="chip" data-cp="2" onclick="setK('colorProfile',2)">Night<small>γ2.6</small></div>
              <div class="chip" data-cp="3" onclick="setK('colorProfile',3)">Raw<small>Linear</small></div>
            </div>
          </div>
          <div class="grp">
            <div class="lrow"><span>Color Warmth (Eye Comfort)</span><span class="hint">White Balance</span></div>
            <div class="grid-3" id="warmGrid">
              <div class="chip active" data-wm="0" onclick="setK('warmth',0)">Neutral<small>5500K</small></div>
              <div class="chip" data-wm="1" onclick="setK('warmth',1)">Soft Warm<small>4200K</small></div>
              <div class="chip" data-wm="2" onclick="setK('warmth',2)">Cozy<small>2900K</small></div>
            </div>
          </div>
          <div class="grp">
            <div class="lrow"><span>FastLED Power Limit</span><span id="maxMaLbl">2500 mA</span></div>
            <input type="range" id="maxMaRange" min="500" max="12000" step="250" value="2500">
          </div>
          <button class="btn pri" style="width:100%;" onclick="sendAct('savePrefs')">★ Save All Settings to Flash</button>
        </section>

        <section class="card">
          <div class="chd"><h2 class="ctitle">WiFi Network</h2><button class="btn sm" id="scanBtn" onclick="scanWifi()">↻ Scan WiFi</button></div>
          <div id="wifiList" style="display:flex;flex-wrap:wrap;gap:6px;margin-bottom:9px;"></div>
          <div class="grp">
            <div class="lrow"><span>SSID</span><span class="hint" id="curSsidLbl">—</span></div>
            <input type="text" id="wSsidIn" maxlength="32" placeholder="2.4 GHz WiFi SSID">
          </div>
          <div class="grp"><input type="text" id="wPassIn" maxlength="64" placeholder="Password (blank = keep current)"></div>
          <div class="hint" style="margin:-4px 0 8px;">Blank chhodne par saved password safe rahega.</div>
          <button class="btn pur" style="width:100%;" onclick="saveWifi()">📶 Save WiFi &amp; Reboot</button>
        </section>

        <section class="card">
          <div class="chd"><h2 class="ctitle">Wireless OTA Firmware Update</h2><span class="hint">Upload .bin</span></div>
          <input type="file" id="otaFile" accept=".bin">
          <button class="btn grn" style="width:100%;margin-top:8px;" id="otaBtn" onclick="uploadOta()">⬆ Upload OTA Firmware</button>
          <div class="prog"><div id="otaBar"></div></div>
          <div class="hint" id="otaStatus" style="margin-top:6px;">Works on both WiFi &amp; Hotspot (<code>192.168.4.1</code>). ArduinoOTA: <code>matrix.local:3232</code>.</div>
        </section>

        <section class="card">
          <div class="chd"><h2 class="ctitle">ESP32-S3 Info</h2><span class="hint" id="upTxt">Up 0s</span></div>
          <div class="hint" style="line-height:1.65;">
            <b>Data Pin:</b> GPIO 5 (FastLED RMT5 + DMA) • <b>RAM/Flash:</b> 16MB / 8MB PSRAM<br>
            <b>Network:</b> <span id="netTxt">—</span>
          </div>
        </section>
      </div>
    </div>
  </div>
</div>

<script>
const $ = id => document.getElementById(id);
let S = {
  mode:'anim', powerOn:true, brightness:65, maxPowerMa:2500, estMa:0,
  game:0, score:0, highScore:0, level:1, gameOver:false, paused:false,
  snakeWrap:true, autoFire:false, pong2P:false,
  anim:0, palette:0, speed:50, autoCycle:false,
  moodStyle:0, colA:'FF7B00', colB:'6E00FF', sleepLeft:0,
  musicStyle:0, infoStyle:0, clock24h:true, espTime:'—',
  roomOk:false, roomTemp:0, roomHum:0, weatherUrl:'http://home-weather.local/data',
  serpentine:true, rotation:0, flipX:false, flipY:false, colorProfile:0, warmth:0,
  ip:'—', wifiMode:'STA', wifiSsid:'', rssi:0, uptime:0, text:'HELLO S3 MATRIX!'
};

let ws = null, wsReady = false, brushColor = '00E5FF', eraserOn = false;
let drawingDown = false, draggingSlider = false, toastT = null;

function toast(msg){
  const t = $('toast'); t.textContent = msg; t.classList.add('show');
  clearTimeout(toastT); toastT = setTimeout(()=>t.classList.remove('show'), 2100);
}

function connectWS(){
  const host = location.hostname || '192.168.4.1';
  ws = new WebSocket(`ws://${host}:81`);
  ws.binaryType = 'arraybuffer';
  ws.onopen = ()=>{ wsReady=true; $('wsDot').classList.remove('off'); wsSend(document.hidden ? 'vis:0' : 'vis:1'); };
  ws.onclose = ()=>{ wsReady=false; $('wsDot').classList.add('off'); $('wsTxt').textContent='Reconnecting...'; setTimeout(connectWS,1500); };
  ws.onmessage = ev => {
    if(ev.data instanceof ArrayBuffer){
      const arr = new Uint8Array(ev.data);
      if(arr.length === 768) drawMirror(arr);
    } else if(typeof ev.data === 'string'){
      try{
        const d = JSON.parse(ev.data);
        S = d; renderState();
        if(d.saved) toast('★ Saved to ESP32-S3 Flash!');
      }catch(e){}
    }
  };
}

function wsSend(msg){
  if(wsReady && ws && ws.readyState === 1) ws.send(msg);
  else if(msg.startsWith('set:')) fetch('/api/set?' + msg.slice(4)).then(r=>r.json()).then(d=>{S=d;renderState();}).catch(()=>{});
  else if(msg.startsWith('act:')) fetch('/api/cmd?action=' + encodeURIComponent(msg.slice(4))).then(r=>r.json()).then(d=>{S=d;renderState();}).catch(()=>{});
}
function wsSendBin(u8){
  if(wsReady && ws && ws.readyState === 1) ws.send(u8);
}

function setK(k, v){ wsSend(`set:${k}=${encodeURIComponent(v)}`); }
function setMode(m){
  if(m === 'setup'){ setTab('setup'); return; }
  setK('mode', m);
  setTab(m === 'calib' ? 'setup' : (m === 'mood' ? 'anim' : m));
}
function sendAct(a){ wsSend(`act:${a}`); }
function tog(k){ setK(k, S[k] ? 0 : 1); }
function gBtn(b){ wsSend('g:' + b); }
function pickGame(id){ wsSend(`set:mode=game&game=${id}`); }
function pickAnim(id){ wsSend(`set:mode=anim&anim=${id}`); }
function moodPreset(a,b,ms){ wsSend(`set:mode=mood&colA=${a}&colB=${b}&moodStyle=${ms}`); }
function brushHex(){ return eraserOn ? '000000' : brushColor; }
function toggleEraser(){ eraserOn = !eraserOn; $('eraserBtn').classList.toggle('pri', eraserOn); }
function applyText(){
  wsSend(`set:mode=text&text=${encodeURIComponent($('marqText').value||'HELLO!')}&colA=${$('txtFg').value.replace('#','')}&colB=${$('txtBg').value.replace('#','')}`);
}
function syncPhoneTime(){
  const epoch = Math.floor(Date.now()/1000); // Pure UTC epoch; ESP32 applies IST (+5:30)
  setK('epoch', epoch);
  toast('⏱ Clock synced with phone!');
}
function saveWxUrl(){
  const u = $('wxUrlIn').value.trim();
  if(!u){ toast('Enter URL'); return; }
  setK('weatherUrl', u);
  toast('DHT11 URL updated!');
}

function setTab(tab){
  const tName = (tab==='text') ? 'draw' : ((tab==='calib'||tab==='setup') ? 'setup' : (tab==='mood' ? 'anim' : tab));
  document.querySelectorAll('.tab').forEach(b=>b.classList.toggle('active', b.dataset.t===tName));
  document.querySelectorAll('.pane').forEach(p=>p.classList.toggle('active', p.id==='pane-'+tName));
}

// ---------- LIVE 16x16 MIRROR ----------
function drawMirror(arr){
  const cv = $('matCanvas'), ctx = cv.getContext('2d'), W = cv.width, cell = W/16;
  ctx.fillStyle = '#03050b'; ctx.fillRect(0,0,W,W);
  for(let y=0;y<16;y++){
    for(let x=0;x<16;x++){
      const i = (y*16+x)*3, r=arr[i], g=arr[i+1], b=arr[i+2];
      const cx = x*cell + cell/2, cy = y*cell + cell/2;
      if(r>2||g>2||b>2){
        ctx.fillStyle=`rgba(${r},${g},${b},0.28)`;
        ctx.beginPath(); ctx.arc(cx,cy,cell*0.48,0,Math.PI*2); ctx.fill();
        ctx.fillStyle=`rgb(${r},${g},${b})`;
        ctx.beginPath(); ctx.arc(cx,cy,cell*0.35,0,Math.PI*2); ctx.fill();
      } else {
        ctx.fillStyle='rgba(148,163,184,0.10)';
        ctx.beginPath(); ctx.arc(cx,cy,cell*0.24,0,Math.PI*2); ctx.fill();
      }
    }
  }
}

let swX=0, swY=0, swSent=false;
const mcv = $('matCanvas');
function canvasXY(e){
  const r = mcv.getBoundingClientRect();
  return [Math.max(0,Math.min(15,Math.floor(((e.clientX-r.left)/r.width)*16))),
          Math.max(0,Math.min(15,Math.floor(((e.clientY-r.top)/r.height)*16)))];
}
mcv.addEventListener('pointerdown', e=>{
  mcv.setPointerCapture(e.pointerId);
  if(S.mode==='draw'){ drawingDown=true; const [x,y]=canvasXY(e); wsSend(`px:${x},${y},${brushHex()}`); }
  else if(S.mode==='game'){ swX=e.clientX; swY=e.clientY; swSent=false; }
});
mcv.addEventListener('pointermove', e=>{
  if(S.mode==='draw' && drawingDown){ const [x,y]=canvasXY(e); wsSend(`px:${x},${y},${brushHex()}`); }
  else if(S.mode==='game' && e.buttons && !swSent){
    const dx=e.clientX-swX, dy=e.clientY-swY;
    if(Math.hypot(dx,dy)>22){ swSent=true; gBtn(Math.abs(dx)>Math.abs(dy)?(dx>0?'R':'L'):(dy>0?'D':'U')); }
  }
});
mcv.addEventListener('pointerup', ()=>{ drawingDown=false; if(S.mode==='game'&&!swSent) gBtn('A'); });

// Repeat-on-hold arcade buttons
document.querySelectorAll('[data-b]').forEach(btn=>{
  let rt=null; const b=btn.dataset.b, rep=btn.dataset.rep==='1';
  const start=e=>{ e.preventDefault(); btn.classList.add('dn'); gBtn(b); if(rep){ clearInterval(rt); rt=setInterval(()=>gBtn(b),115); } };
  const stop=()=>{ btn.classList.remove('dn'); clearInterval(rt); };
  btn.addEventListener('pointerdown',start); btn.addEventListener('pointerup',stop);
  btn.addEventListener('pointercancel',stop); btn.addEventListener('pointerleave',stop);
});

// ---------- LIVE MUSIC SYNC (SONG / MIC / TAP BPM) ----------
let audioCtx=null, analyser=null, srcNode=null, micStream=null, musRaf=null, lastMusTx=0;
let bpmTaps=[], bpmTimer=null, bpmMs=0, beatPhase=0;
let musGain = 1.6;
const musBuf = new Uint8Array(17);
musBuf[0] = 0x4D; // 'M' magic header

function ensureAudioCtx(){
  if(!audioCtx) audioCtx = new (window.AudioContext || window.webkitAudioContext)();
  if(audioCtx.state === 'suspended') audioCtx.resume();
}

function startFftLoop(label){
  cancelAnimationFrame(musRaf);
  clearInterval(bpmTimer);
  $('stopMusBtn').style.display='inline-flex';
  $('musStat').textContent = label;
  const freq = new Uint8Array(analyser.frequencyBinCount);
  const loop = (ts)=>{
    musRaf = requestAnimationFrame(loop);
    if(ts - lastMusTx < 42) return; // ~24 FPS
    lastMusTx = ts;
    analyser.getByteFrequencyData(freq);
    for(let i=0;i<16;i++){
      const idx = Math.min(freq.length-1, Math.floor(Math.pow(i/16, 1.35) * (freq.length-1)));
      musBuf[i+1] = Math.min(255, Math.round(freq[idx] * musGain));
    }
    wsSendBin(musBuf);
  };
  musRaf = requestAnimationFrame(loop);
}

const audioEl = $('audioEl');
$('songInput').addEventListener('change', e=>{
  const f = e.target.files[0]; if(!f) return;
  stopAllMusic();
  audioEl.src = URL.createObjectURL(f);
  ensureAudioCtx();
  if(!srcNode){
    srcNode = audioCtx.createMediaElementSource(audioEl);
    analyser = audioCtx.createAnalyser();
    analyser.fftSize = 64;
    analyser.smoothingTimeConstant = 0.72;
    srcNode.connect(analyser);
    analyser.connect(audioCtx.destination);
  }
  setK('mode','music');
  audioEl.play().catch(()=>{});
  startFftLoop('Playing Song (FFT)');
});

async function toggleMic(){
  if(micStream){ stopAllMusic(); return; }
  if(!navigator.mediaDevices || !navigator.mediaDevices.getUserMedia){
    $('micNote').innerHTML = '<b>Mic blocked on HTTP!</b> Song Player ya Tap Beat use karein, ya Chrome flag <code>unsafely-treat-insecure-origin-as-secure</code> enable karein.';
    toast('Mic needs HTTPS/flag'); return;
  }
  try{
    stopAllMusic();
    micStream = await navigator.mediaDevices.getUserMedia({audio:true});
    ensureAudioCtx();
    const ms = audioCtx.createMediaStreamSource(micStream);
    analyser = audioCtx.createAnalyser();
    analyser.fftSize = 64;
    analyser.smoothingTimeConstant = 0.7;
    ms.connect(analyser);
    $('micBtn').textContent = '■ Stop Mic';
    setK('mode','music');
    startFftLoop('Live Room Mic');
  }catch(err){
    $('micNote').innerHTML = '<b>Mic permission denied/blocked.</b> Song Player ya Tap Beat use karein!';
    toast('Mic unavailable');
  }
}

function tapBpm(){
  const now = performance.now();
  if(bpmTaps.length && now - bpmTaps[bpmTaps.length-1] > 2000) bpmTaps = [];
  bpmTaps.push(now);
  if(bpmTaps.length > 6) bpmTaps.shift();
  setK('mode','music');
  fireBeatPulse(1.0);
  if(bpmTaps.length >= 2){
    let sum = 0;
    for(let i=1;i<bpmTaps.length;i++) sum += bpmTaps[i]-bpmTaps[i-1];
    bpmMs = Math.max(250, Math.min(1500, Math.round(sum/(bpmTaps.length-1))));
    $('bpmLbl').textContent = Math.round(60000/bpmMs);
    clearInterval(bpmTimer);
    $('stopMusBtn').style.display='inline-flex';
    $('musStat').textContent = `Beat Sync ${Math.round(60000/bpmMs)} BPM`;
    bpmTimer = setInterval(()=>fireBeatPulse(1.0), bpmMs);
  }
}
function fireBeatPulse(strength){
  for(let i=0;i<16;i++){
    const curve = 1.0 - Math.abs(i-7.5)/10.0;
    musBuf[i+1] = Math.min(255, Math.round((140 + Math.random()*115) * curve * strength * (musGain/1.6)));
  }
  wsSendBin(musBuf);
}

function stopAllMusic(){
  cancelAnimationFrame(musRaf);
  clearInterval(bpmTimer);
  audioEl.pause();
  if(micStream){ micStream.getTracks().forEach(t=>t.stop()); micStream=null; }
  $('micBtn').textContent = '🎙 Start Room Mic';
  $('stopMusBtn').style.display='none';
  $('musStat').textContent = 'Idle';
  $('bpmLbl').textContent = '—';
}

// ---------- WIFI SCAN & WEB OTA ----------
async function scanWifi(){
  const b = $('scanBtn'); b.textContent='Scanning...';
  try{
    const r = await fetch('/api/wifi/scan');
    const nets = await r.json();
    const box = $('wifiList'); box.innerHTML = '';
    if(!nets.length) box.innerHTML='<span class="hint">No 2.4GHz networks found</span>';
    else nets.forEach(n=>{
      const btn = document.createElement('button');
      btn.className='btn sm'; btn.textContent=`${n.ssid} (${n.rssi} dBm)`;
      btn.onclick=()=>{$('wSsidIn').value=n.ssid;};
      box.appendChild(btn);
    });
  }catch(e){ toast('Scan failed'); }
  b.textContent='↻ Scan WiFi';
}
async function saveWifi(){
  const s=$('wSsidIn').value.trim(), p=$('wPassIn').value;
  if(!s){ toast('Enter SSID'); return; }
  await fetch(`/api/wifi/save?ssid=${encodeURIComponent(s)}&pass=${encodeURIComponent(p)}`).catch(()=>{});
  toast('Saved! Rebooting...');
}

function uploadOta(){
  const f = $('otaFile').files[0];
  if(!f){ toast('Pick a .bin firmware file'); return; }
  const btn = $('otaBtn'), bar = $('otaBar'), st = $('otaStatus');
  btn.disabled = true; st.textContent = 'Uploading... 0%';
  const fd = new FormData(); fd.append('update', f, f.name);
  const xhr = new XMLHttpRequest();
  xhr.open('POST', '/update', true);
  xhr.upload.onprogress = e => {
    if(e.lengthComputable){
      const pct = Math.round((e.loaded/e.total)*100);
      bar.style.width = pct + '%';
      st.textContent = `Uploading... ${pct}%`;
    }
  };
  xhr.onload = () => {
    btn.disabled = false;
    if(xhr.status === 200){ bar.style.width='100%'; st.textContent='✅ Success! Rebooting ESP32-S3...'; toast('OTA Complete!'); }
    else { st.textContent='❌ Failed: ' + xhr.responseText; }
  };
  xhr.onerror = () => { btn.disabled=false; st.textContent='❌ Upload error'; };
  xhr.send(fd);
}

// ---------- CONTROLS ----------
document.querySelectorAll('#drawSwatches .sw').forEach(sw=>{
  sw.addEventListener('click', ()=>{
    eraserOn=false; $('eraserBtn').classList.remove('pri');
    brushColor=sw.dataset.c; $('brushPick').value='#'+brushColor.toLowerCase();
    document.querySelectorAll('#drawSwatches .sw').forEach(x=>x.classList.toggle('active',x===sw));
  });
});
$('brushPick').addEventListener('input', e=>{ eraserOn=false; brushColor=e.target.value.replace('#','').toUpperCase(); });
$('gainRange').addEventListener('input', e=>{ musGain=Number(e.target.value)/10; $('gainLbl').textContent=musGain.toFixed(1)+'×'; });

let slT={};
function bindSl(id,key,lbl,fmt){
  const el=$(id);
  el.addEventListener('input', ()=>{ draggingSlider=true; $(lbl).textContent=fmt(el.value); clearTimeout(slT[key]); slT[key]=setTimeout(()=>setK(key,el.value),90); });
  el.addEventListener('change', ()=>{ draggingSlider=false; setK(key,el.value); });
}
bindSl('briRange','brightness','briLbl',v=>`${v} / 255`);
bindSl('spdRange','speed','spdLbl',v=>v);
bindSl('heartSpdRange','heartSpeed','heartSpdLbl',v=>`${v} • ${Math.round((0.22+(v/100)*1.45)*60)} BPM`);
bindSl('maxMaRange','maxPowerMa','maxMaLbl',v=>`${v} mA`);
$('colAPick').addEventListener('input', e=>{ $('colALbl').textContent=e.target.value.toUpperCase(); setK('colA',e.target.value.replace('#','')); });
$('colBPick').addEventListener('input', e=>{ $('colBLbl').textContent=e.target.value.toUpperCase(); setK('colB',e.target.value.replace('#','')); });

window.addEventListener('keydown', e=>{
  if(e.target.tagName==='INPUT' || S.mode!=='game') return;
  const k=e.key;
  if(k==='ArrowUp'||k==='w'||k==='W'){e.preventDefault();gBtn('U');}
  else if(k==='ArrowDown'||k==='s'||k==='S'){e.preventDefault();gBtn('D');}
  else if(k==='ArrowLeft'){e.preventDefault();gBtn('L');}
  else if(k==='ArrowRight'){e.preventDefault();gBtn('R');}
  else if(k==='a'||k==='A'){e.preventDefault();gBtn(S.pong2P&&S.game===3?'2L':'L');}
  else if(k==='d'||k==='D'){e.preventDefault();gBtn(S.pong2P&&S.game===3?'2R':'R');}
  else if(k===' '){e.preventDefault();gBtn('A');}
  else if(k==='Shift'||k==='x'||k==='X') gBtn('B');
  else if(k==='Enter'||k==='r'||k==='R') gBtn('S');
});

function renderState(){
  $('wsTxt').textContent = wsReady ? (S.ip || location.hostname) : 'Reconnecting...';
  $('netBadge').textContent = S.wifiMode==='AP' ? '• AP' : (S.rssi ? `• ${S.rssi}dBm` : '');
  $('maPill').textContent = `${S.estMa} mA`;

  if(S.roomOk){
    $('roomPill').style.display='inline-block';
    $('rmT').textContent = S.roomTemp + '°C';
    $('rmH').textContent = S.roomHum + '%';
    $('wxTemp').textContent = S.roomTemp + '°C';
    $('wxHum').textContent = S.roomHum + '%';
    $('wxStatus').textContent = 'Live DHT11 ✓';
  } else {
    $('roomPill').style.display='none';
    $('wxTemp').textContent = '--°C';
    $('wxHum').textContent = '--%';
    $('wxStatus').textContent = S.wifiMode==='AP' ? 'Offline (AP mode)' : 'Waiting for DHT11...';
  }

  const pwr=$('pwrBtn'); pwr.classList.toggle('off',!S.powerOn); pwr.textContent=S.powerOn?'⏻ ON':'⏻ OFF';
  const mLbl={game:'🎮 Games',anim:'✨ Vibes',mood:'🌙 Mood',music:'🎵 Music Sync',info:'🕐 Clock / Room',draw:'🎨 Draw',text:'🔤 Text',calib:'⚙️ Test'};
  $('modeInfo').textContent = 'Mode: ' + (mLbl[S.mode]||S.mode);
  $('canvasHint').textContent = S.mode==='draw'?'Touch/Drag to Paint':(S.mode==='game'?'Swipe / Tap':'Live Mirror');
  $('sleepBadge').textContent = S.sleepLeft>0 ? `⏲ ${Math.ceil(S.sleepLeft/60)}m` : '';
  $('overBanner').classList.toggle('show', S.mode==='game'&&S.gameOver);
  $('overScore').textContent = `Score: ${S.score} • Best: ${S.highScore}`;

  $('scVal').textContent=S.score; $('hiVal').textContent=S.highScore; $('lvlVal').textContent=S.level;
  $('pauseBtn').textContent=S.paused?'Resume':'Pause';
  $('clkTxt').textContent='ESP Time: ' + (S.espTime || '—');

  document.querySelectorAll('#gameGrid .chip').forEach(c=>c.classList.toggle('active',Number(c.dataset.g)===S.game));
  document.querySelectorAll('#animGrid .chip').forEach(c=>c.classList.toggle('active',Number(c.dataset.a)===S.anim));
  document.querySelectorAll('#palGrid .chip').forEach(c=>c.classList.toggle('active',Number(c.dataset.p)===S.palette));
  document.querySelectorAll('#moodStyleGrid .chip').forEach(c=>c.classList.toggle('active',Number(c.dataset.ms)===S.moodStyle));
  document.querySelectorAll('#musStyleGrid .chip').forEach(c=>c.classList.toggle('active',Number(c.dataset.mu)===S.musicStyle));
  document.querySelectorAll('#infoStyleGrid .chip').forEach(c=>c.classList.toggle('active',Number(c.dataset.in)===S.infoStyle));
  $('heartOnlyBtn').classList.toggle('pri', S.infoStyle===4);
  $('heartOnlyBtn').classList.toggle('pur', S.infoStyle!==4);
  document.querySelectorAll('#rotGrid .chip').forEach(c=>c.classList.toggle('active',Number(c.dataset.r)===S.rotation));
  document.querySelectorAll('#cProfGrid .chip').forEach(c=>c.classList.toggle('active',Number(c.dataset.cp)===S.colorProfile));
  document.querySelectorAll('#warmGrid .chip').forEach(c=>c.classList.toggle('active',Number(c.dataset.wm)===S.warmth));

  $('p2Bar').classList.toggle('show', S.game===3 && S.pong2P);
  $('togWrap').classList.toggle('on', S.snakeWrap);
  $('togAutoFire').classList.toggle('on', S.autoFire);
  $('togPong2p').classList.toggle('on', S.pong2P);
  $('togCycle').classList.toggle('on', S.autoCycle);
  $('tog24h').classList.toggle('on', S.clock24h);
  $('togSerp').classList.toggle('on', S.serpentine);
  $('togCalib').classList.toggle('on', S.mode==='calib');
  $('togFx').classList.toggle('on', S.flipX);
  $('togFy').classList.toggle('on', S.flipY);

  if(!draggingSlider){
    $('briRange').value=S.brightness; $('briLbl').textContent=`${S.brightness} / 255`;
    $('spdRange').value=S.speed; $('spdLbl').textContent=S.speed;
    const hs = S.heartSpeed || 50;
    $('heartSpdRange').value=hs; $('heartSpdLbl').textContent=`${hs} • ${Math.round((0.22+(hs/100)*1.45)*60)} BPM`;
    $('maxMaRange').value=S.maxPowerMa; $('maxMaLbl').textContent=`${S.maxPowerMa} mA`;
  }
  $('colAPick').value='#'+S.colA.toLowerCase(); $('colALbl').textContent='#'+S.colA.toUpperCase();
  $('colBPick').value='#'+S.colB.toLowerCase(); $('colBLbl').textContent='#'+S.colB.toUpperCase();
  if(document.activeElement !== $('wxUrlIn') && !$('wxUrlIn').value && S.weatherUrl) $('wxUrlIn').value=S.weatherUrl;
  $('curSsidLbl').textContent = S.wifiSsid || '—';
  if(document.activeElement !== $('wSsidIn') && !$('wSsidIn').value && S.wifiSsid) $('wSsidIn').value=S.wifiSsid;
  const u=S.uptime||0;
  $('upTxt').textContent = u>=60 ? `Up ${Math.floor(u/60)}m ${u%60}s` : `Up ${u}s`;
  $('netTxt').textContent = S.wifiMode==='AP'
    ? `Hotspot "ESP32S3-Matrix16" • http://${S.ip}`
    : `WiFi (${S.wifiSsid}) • http://${S.ip} (http://matrix.local)`;
}

// Pause live 16x16 mirror when phone screen locks / tab hides so ESP32-S3 never stalls on sleeping sockets
document.addEventListener('visibilitychange', ()=>{
  if(wsReady && ws && ws.readyState === 1){
    ws.send(document.hidden ? 'vis:0' : 'vis:1');
  }
});

fetch('/api/state').then(r=>r.json()).then(d=>{ S=d; renderState(); setTab(S.mode); }).catch(()=>{});
connectWS();
</script>
</body>
</html>)rawliteral";
