// ============================================================
// Config-driven speedometer cluster with realistic features
// ============================================================

const THEMES = {
  dark: {
    bg: '#0a0a0f', panel: '#111118', border: '#2a2a3a',
    text: '#ffffff', text2: '#8888aa', text3: '#444466',
    accent: '#00d4ff', needle: '#ff3355', needleGlow: 'rgba(255, 51, 85, 0.4)',
    redline: '#ff2244', green: '#00ff88', yellow: '#ffaa22',
    bar: '#ffffff', tickMinor: '#333355', tickMajor: '#ccccdd'
  },
  midnight: {
    bg: '#050510', panel: '#0a0a1e', border: '#1a1a4a',
    text: '#e0e0ff', text2: '#6666aa', text3: '#333366',
    accent: '#7744ff', needle: '#ff4488', needleGlow: 'rgba(255, 68, 136, 0.4)',
    redline: '#ff2266', green: '#44ff88', yellow: '#ffcc22',
    bar: '#aa88ff', tickMinor: '#222255', tickMajor: '#8888cc'
  },
  racing: {
    bg: '#0a0000', panel: '#180808', border: '#3a1a1a',
    text: '#ffffff', text2: '#aa6666', text3: '#663333',
    accent: '#ff4400', needle: '#ff0000', needleGlow: 'rgba(255, 0, 0, 0.5)',
    redline: '#ff0000', green: '#00cc44', yellow: '#ffaa00',
    bar: '#ff4400', tickMinor: '#331111', tickMajor: '#cc8888'
  },
  classic: {
    bg: '#1a1a10', panel: '#222218', border: '#444433',
    text: '#ffffcc', text2: '#aaaa88', text3: '#666655',
    accent: '#ffcc00', needle: '#ff6600', needleGlow: 'rgba(255, 102, 0, 0.4)',
    redline: '#ff3300', green: '#88cc00', yellow: '#ffcc00',
    bar: '#ffffcc', tickMinor: '#444433', tickMajor: '#ccccaa'
  }
};

let config = null;
let currentTheme = 'dark';
let state = { speed: 0, rpm: 0, fuel: 50, temp: 90, batt: 13.0, mpg: 0 };

// Simulation state
let ignitionOn = false;
let engineOn = false;
let simOdometer = 128450;
let simTrip = 342.7;
let simMpg = 0;
let simVoltage = 12.0;

// Animation state
let sweepAnim = 0;
let sweepDone = false;
let selfTestTimer = 0;
let selfTestActive = false;

// Scenario state
let playing = false;
let currentScenario = 'manual';
let scenarioStep = 0;
let scenarioTimer = 0;
let lastTime = 0;
let frameCount = 0;
let fps = 0;
let fpsTime = 0;

// Toggles
let showDigital = true;
let showWarnings = true;
let showPanel = true;

// Turn signal state
let turnSignalInterval = null;
let turnSignalState = { left: false, right: false };

// Canvas dimensions
const W = 1344, H = 576;

// ============================================================
// Canvas setup
// ============================================================

const canvas = document.getElementById('cluster');
const ctx = canvas.getContext('2d');

function initCanvas() {
  const d = config.display;
  canvas.width = d.width;
  canvas.height = d.height;
  const vh = window.innerHeight - 20;
  const vw = window.innerWidth - 320;
  const s = Math.min(vw / d.width, vh / d.height, 1);
  canvas.style.width = (d.width * s) + 'px';
  canvas.style.height = (d.height * s) + 'px';
}

// ============================================================
// Drawing helpers
// ============================================================

function T() { return THEMES[currentTheme]; }

function drawLine(x1, y1, x2, y2, color, width) {
  ctx.strokeStyle = color;
  ctx.lineWidth = width;
  ctx.beginPath();
  ctx.moveTo(x1, y1);
  ctx.lineTo(x2, y2);
  ctx.stroke();
}

function drawArc(cx, cy, r, sa, ea, color, width) {
  ctx.strokeStyle = color;
  ctx.lineWidth = width;
  ctx.beginPath();
  ctx.arc(cx, cy, r, sa, ea);
  ctx.stroke();
}

function drawCircle(cx, cy, r, fill, stroke) {
  ctx.beginPath();
  ctx.arc(cx, cy, r, 0, Math.PI * 2);
  if (fill) { ctx.fillStyle = fill; ctx.fill(); }
  if (stroke) { ctx.strokeStyle = stroke; ctx.lineWidth = 2; ctx.stroke(); }
}

function drawText(text, x, y, size, color, align) {
  ctx.fillStyle = color;
  ctx.font = (size >= 16 ? '600 ' : '') + size + "px 'SF Pro Display', 'Segoe UI', 'Helvetica Neue', Arial, sans-serif";
  ctx.textAlign = align || 'center';
  ctx.textBaseline = 'middle';
  ctx.fillText(text, x, y);
}

function drawGlowLine(x1, y1, x2, y2, color, width, glowColor) {
  ctx.shadowColor = glowColor || color;
  ctx.shadowBlur = 12;
  drawLine(x1, y1, x2, y2, color, width);
  ctx.shadowBlur = 0;
}

// ============================================================
// Circular dial renderer (speedometer or tachometer)
// ============================================================

function drawDial(cx, cy, radius, dialConfig, value, label, unit, redlineStart, showDigital, showNeedle) {
  const max = dialConfig.maxSpeed || dialConfig.maxRPM;
  const arcDeg = dialConfig.arcDegrees || 270;
  const arcRad = (arcDeg / 360) * Math.PI * 2;
  const startAngle = Math.PI * 1.25; // 225
  const endAngle = startAngle + arcRad;
  const redlinePct = redlineStart / max;
  const redlineAngle = startAngle + arcRad * redlinePct;
  const t = T();

  // Outer bezel
  const bezelGrad = ctx.createRadialGradient(cx, cy, radius - 10, cx, cy, radius + 8);
  bezelGrad.addColorStop(0, t.border);
  bezelGrad.addColorStop(1, t.bg);
  drawCircle(cx, cy, radius + 6, bezelGrad, t.border);

  // Dial face
  const faceGrad = ctx.createRadialGradient(cx, cy - radius * 0.3, 0, cx, cy, radius);
  faceGrad.addColorStop(0, '#1a1a2a');
  faceGrad.addColorStop(1, '#08080e');
  drawCircle(cx, cy, radius, faceGrad, t.border);

  // Arc tracks
  drawArc(cx, cy, radius - 8, redlineAngle, endAngle, t.redline, 10);

  // Subtle arc glow
  ctx.globalAlpha = 0.15;
  drawArc(cx, cy, radius - 8, redlineAngle, endAngle, t.redline, 20);
  ctx.globalAlpha = 1;

  // Main arc
  drawArc(cx, cy, radius - 8, startAngle, redlineAngle, t.tickMajor, 10);

  // Tick marks
  const ticks = dialConfig.tickNumbers;
  for (let i = 0; i < ticks.length; i++) {
    const t2 = i / (ticks.length - 1);
    const angle = startAngle + arcRad * t2;
    const isMajor = ticks[i] % (dialConfig.maxRPM ? 2000 : 40) === 0;
    const isMid = ticks[i] % (dialConfig.maxRPM ? 1000 : 20) === 0;

    const innerR = isMajor ? radius - 30 : (isMid ? radius - 22 : radius - 14);
    const outerR = radius - 6;

    const x1 = cx + Math.cos(angle) * innerR;
    const y1 = cy + Math.sin(angle) * innerR;
    const x2 = cx + Math.cos(angle) * outerR;
    const y2 = cy + Math.sin(angle) * outerR;

    let color;
    if (ticks[i] >= redlineStart) color = t.redline;
    else if (isMajor) color = t.tickMajor;
    else if (isMid) color = t.tickMinor;
    else color = t.tickMinor;

    drawLine(x1, y1, x2, y2, color, isMajor ? 2.5 : 1);
  }

  // Numbers
  for (let i = 0; i < ticks.length; i++) {
    const t2 = i / (ticks.length - 1);
    const angle = startAngle + arcRad * t2;
    const isMajor = ticks[i] % (dialConfig.maxRPM ? 2000 : 40) === 0;
    if (!isMajor) continue;

    const labelR = radius - 48;
    const lx = cx + Math.cos(angle) * labelR;
    const ly = cy + Math.sin(angle) * labelR;

    let numLabel = ticks[i].toString();
    if (dialConfig.maxRPM) numLabel = (ticks[i] / 1000).toFixed(ticks[i] % 2000 === 0 ? 0 : 1);

    let color = ticks[i] >= redlineStart ? t.redline : t.text;
    drawText(numLabel, lx, ly, 18, color);
  }

  // Needle
  if (showNeedle) {
    const needlePct = Math.min(value / max, 1);
    const needleAngle = startAngle + arcRad * needlePct;
    const needleLen = radius - 24;

    const nx = cx + Math.cos(needleAngle) * needleLen;
    const ny = cy + Math.sin(needleAngle) * needleLen;

    // Needle glow
    drawGlowLine(cx, cy, nx, ny, t.needle, 3, t.needleGlow);

    // Center cap
    drawCircle(cx, cy, 10, '#1a1a2a', t.border);
    drawCircle(cx, cy, 4, t.needle);
  }

  // Digital readout
  if (showDigital) {
    const displayVal = dialConfig.maxRPM ? Math.round(value) : Math.round(value);
    drawText(displayVal.toString(), cx, cy + radius * 0.42, 44, t.text);
    if (dialConfig.maxRPM) {
      drawText('RPM', cx, cy + radius * 0.42 + 28, 14, t.text2);
    } else {
      drawText(unit, cx, cy + radius * 0.42 + 30, 15, t.text2);
    }
  }

  // Label at top
  drawText(label, cx, cy - radius * 0.55, 12, t.text3);
}

// ============================================================
// Bottom row - four small circular gauges
// ============================================================

function getGear(rpm, speed) {
  if (speed < 1 && rpm < 500) return 'P';
  if (rpm > 300 && rpm < 800 && speed < 3) return 'R';
  if (rpm < 300) return 'N';
  if (rpm < 1500 && speed < 15) return '1';
  if (rpm < 2500 && speed < 30) return '2';
  if (rpm < 4000 && speed < 55) return '3';
  if (rpm < 5500 && speed < 75) return '4';
  if (rpm < 7000 && speed < 100) return '5';
  return '6';
}

function drawMiniDial(cx, cy, radius, gauge, t) {
  const { label, value, min, max, unit, arc: arcDeg, color, gearVal } = gauge;
  const arcRad = (arcDeg / 360) * Math.PI * 2;
  const startAngle = Math.PI * 1.25;
  const endAngle = startAngle + arcRad;
  const pct = Math.max(0, Math.min(1, (value - min) / (max - min)));
  const valueAngle = startAngle + arcRad * pct;

  // Gear gauge - no needle, just show the letter
  if (gearVal) {
    drawCircle(cx, cy, radius + 3, null, t.border);
    drawArc(cx, cy, radius - 6, startAngle, endAngle, 'rgba(30,30,50,0.8)', 5);
    drawText(gearVal, cx, cy, 22, t.accent);
    drawText(label, cx, cy + radius + 12, 8, t.text3);
    return;
  }

  // Outer ring
  drawCircle(cx, cy, radius + 3, null, t.border);

  // Background arc
  drawArc(cx, cy, radius - 6, startAngle, endAngle, 'rgba(30,30,50,0.8)', 5);

  // Value arc (colored)
  if (pct > 0.01) {
    drawArc(cx, cy, radius - 6, startAngle, valueAngle, color, 5);
    // Glow on value arc
    ctx.globalAlpha = 0.25;
    drawArc(cx, cy, radius - 6, startAngle, valueAngle, color, 12);
    ctx.globalAlpha = 1;
  }

  // Needle
  if (pct > 0.005) {
    const needleLen = radius - 16;
    const nx = cx + Math.cos(valueAngle) * needleLen;
    const ny = cy + Math.sin(valueAngle) * needleLen;
    const glowC = color.includes('rgb') ? color.replace(')', ', 0.3)').replace('rgb', 'rgba')
                   : `rgba(${hexToRgb(color)}, 0.3)`;
    drawGlowLine(cx, cy, nx, ny, color, 1.5, glowC);
  }

  // Center value
  let displayVal;
  if (unit === '%') displayVal = Math.round(value);
  else if (unit === 'C') displayVal = Math.round(value) + '°';
  else if (unit === 'V') displayVal = value.toFixed(1);
  else displayVal = value.toFixed(1);
  drawText(displayVal, cx, cy - 4, 14, t.text);
  drawText(unit, cx, cy + 10, 8, t.text2);

  // Label below
  drawText(label, cx, cy + radius + 12, 8, t.text3);
}

function hexToRgb(hex) {
  const r = parseInt(hex.slice(1, 3), 16);
  const g = parseInt(hex.slice(3, 5), 16);
  const b = parseInt(hex.slice(5, 7), 16);
  return `${r}, ${g}, ${b}`;
}

function drawBottomPanel() {
  if (!showPanel) return;
  const t = T();
  const gaugeR = 52;
  const gaugeY = H * 0.82;
  const spacing = 6;
  const totalW = gaugeR * 8 + spacing * 3;
  const startX = (W - totalW) / 2;

  const gear = getGear(state.rpm, state.speed);
  const gauges = [
    { label: 'TEMP', value: state.temp, min: 40, max: 160, unit: 'C', arc: 270, color: state.temp > 110 ? t.redline : t.green },
    { label: 'BATTERY', value: state.batt, min: 8, max: 16, unit: 'V', arc: 270, color: (state.batt < 11 || state.batt > 15) ? t.redline : t.yellow },
    { label: 'GEAR', value: 0, min: 0, max: 6, unit: '', arc: 180, color: t.accent, gearVal: gear },
    { label: 'FUEL', value: state.fuel, min: 0, max: 100, unit: '%', arc: 270, color: t.accent }
  ];

  for (let i = 0; i < gauges.length; i++) {
    const g = gauges[i];
    const cx = startX + gaugeR * 2 + i * (gaugeR * 2 + spacing);
    drawMiniDial(cx, gaugeY, gaugeR, g, t);
  }
}

// ============================================================
// Center display - between the two main dials
// ============================================================

function drawCenterDisplay() {
  const t = T();
  const cx = W / 2;
  const cy = H * 0.48;

  // Background panel
  const panelW = 200;
  const panelH = 160;
  const px = cx - panelW / 2;
  const py = cy - panelH / 2;
  ctx.fillStyle = 'rgba(10,10,18,0.85)';
  ctx.beginPath();
  ctx.roundRect(px, py, panelW, panelH, 10);
  ctx.fill();
  ctx.strokeStyle = t.border;
  ctx.lineWidth = 1;
  ctx.stroke();

  // Self-test: show SECURITY message
  if (selfTestActive) {
    ctx.save();
    ctx.fillStyle = '#ff3333';
    ctx.font = 'bold 16px sans-serif';
    ctx.textAlign = 'center';
    ctx.textBaseline = 'middle';
    ctx.shadowColor = '#ff3333';
    ctx.shadowBlur = 8;
    ctx.fillText('SECURITY', cx, py + 40);
    ctx.shadowBlur = 0;
    ctx.restore();
    return;
  }

  // Odometer at top
  drawText('ODO', cx, py + 20, 9, t.text3);
  const odoStr = Math.floor(simOdometer).toString().padStart(6, '0');
  drawText(odoStr, cx, py + 36, 16, t.text);
  drawText('km', cx, py + 50, 9, t.text3);

  // Trip below odometer
  drawText('TRIP', cx, py + 68, 8, t.text3);
  drawText(simTrip.toFixed(1), cx, py + 82, 14, t.accent);

  // Gear indicator
  let gear = 'N';
  if (state.speed < 1 && state.rpm < 500) gear = 'P';
  else if (state.speed > 2) gear = 'D';
  if (state.rpm > 1000 && state.speed < 8) gear = '1';
  if (state.rpm > 2000 && state.speed < 15) gear = '2';
  if (state.rpm > 3000 && state.speed < 30) gear = '3';
  if (state.rpm > 4000 && state.speed < 50) gear = '4';
  if (state.rpm > 5500 && state.speed < 70) gear = '5';
  if (state.rpm > 6500) gear = '6';

  drawText('GEAR', cx, py + 116, 8, t.text3);
  drawText(gear, cx, py + 134, 22, t.accent);
}

// ============================================================
// Warnings
// ============================================================

function drawWarnings() {
  if (!showWarnings) return;

  const t = T();
  const x = W / 2 - 120;
  const y = H * config.layout.warningsY;

  // Turn signals (left and right)
  if (state._leftTurn) {
    drawText('◀', x, y, 14, t.green);
    ctx.globalAlpha = 0.3;
    drawText('◀', x, y, 24, t.green);
    ctx.globalAlpha = 1;
  }
  if (state._rightTurn) {
    drawText('▶', x + 240, y, 14, t.green);
    ctx.globalAlpha = 0.3;
    drawText('▶', x + 240, y, 24, t.green);
    ctx.globalAlpha = 1;
  }

  // Self-test: show all warnings briefly
  if (selfTestActive) {
    const cycleT = (selfTestTimer % 1200) / 1200;
    if (cycleT < 0.7) {
      // Blink all warning lights
      const allWarn = ['CHK ENG', 'OIL', 'BAT', 'ABS', 'SRS', 'BRAKE', 'SEAT', 'FUEL'];
      for (let i = 0; i < allWarn.length; i++) {
        const wx = x + i * 55;
        ctx.globalAlpha = 0.6 + Math.sin(selfTestTimer * 0.02) * 0.4;
        drawText(allWarn[i], wx, y, 9, t.redline);
        ctx.globalAlpha = 1;
      }
    }
  }

  // Standard warnings
  const warnings = [];
  if (state.fuel < 15) warnings.push('FUEL');
  if (state.temp > 110) warnings.push('TEMP');
  if (state.batt < 11 || state.batt > 15) warnings.push('BAT');
  if (state.rpm > 7000) warnings.push('RPM');

  let warnOffset = state._leftTurn ? 1 : 0;
  if (state._rightTurn) warnOffset = 1;
  for (let i = 0; i < warnings.length; i++) {
    const wx = x + warnOffset * 30 + i * 55;
    drawText(warnings[i], wx + 22, y, 10, t.redline);
  }
}

// ============================================================
// Scenario system
// ============================================================

function lerp(a, b, t2) { return a + (b - a) * t2; }
function smoothstep(t2) { return t2 * t2 * (3 - 2 * t2); }

function getScenario(name) {
  return config.scenarios[name] || null;
}

// ============================================================
// State update
// ============================================================

function updateState(dt) {
  if (playing && currentScenario !== 'manual') {
    const steps = getScenario(currentScenario);
    if (steps && scenarioStep < steps.length) {
      scenarioTimer += dt;
      const step = steps[scenarioStep];
      const t2 = Math.min(scenarioTimer / step.duration, 1);
      const st = smoothstep(t2);

      state.speed = lerp(state.speed, step.speed, st * 0.05);
      state.rpm = lerp(state.rpm, step.rpm, st * 0.05);
      state.fuel = lerp(state.fuel, step.fuel, st * 0.05);
      state.temp = lerp(state.temp, step.temp, st * 0.05);
      state.batt = lerp(state.batt, step.batt, st * 0.05);

      updateSliders();

      if (scenarioTimer >= step.duration) {
        scenarioTimer = 0;
        scenarioStep++;
        if (scenarioStep >= steps.length) {
          playing = false;
          document.getElementById('playBtn').textContent = 'Play';
          document.getElementById('scenarioName').textContent = 'Complete';
        }
      }
    }
  }

  if (currentScenario === 'manual') {
    const ts = {
      speed: parseFloat(document.getElementById('speedSlider').value),
      rpm: parseFloat(document.getElementById('rpmSlider').value),
      fuel: parseFloat(document.getElementById('fuelSlider').value),
      temp: parseFloat(document.getElementById('tempSlider').value),
      batt: parseFloat(document.getElementById('battSlider').value) / 10
    };
    state.speed = lerp(state.speed, ts.speed, 0.15);
    state.rpm = lerp(state.rpm, ts.rpm, 0.15);
    state.fuel = lerp(state.fuel, ts.fuel, 0.15);
    state.temp = lerp(state.temp, ts.temp, 0.15);
    state.batt = lerp(state.batt, ts.batt, 0.15);
  }

  // Engine simulation
  if (engineOn) {
    // Temp oscillates around normal range
    state.temp += Math.sin(selfTestTimer * 0.002) * 0.02;

    // Voltage oscillation (alternator ripple)
    state.batt += (Math.sin(selfTestTimer * 0.01) * 0.03 + (Math.random() - 0.5) * 0.02);

    // MPG based on speed
    if (state.speed > 1) {
      state.mpg = Math.max(5, 50 - state.speed * 0.25 + (Math.random() - 0.5) * 2);
    } else {
      state.mpg = 0;
    }

    // Odometer / trip
    const kmPerSec = state.speed / 3600;
    simOdometer += kmPerSec;
    simTrip += kmPerSec;
  }
}

function updateSliders() {
  document.getElementById('speedSlider').value = Math.round(state.speed);
  document.getElementById('rpmSlider').value = Math.round(state.rpm);
  document.getElementById('fuelSlider').value = Math.round(state.fuel);
  document.getElementById('tempSlider').value = Math.round(state.temp);
  document.getElementById('battSlider').value = Math.round(state.batt * 10);
  updateDisplays();
}

function updateDisplays() {
  document.getElementById('speedVal').textContent = Math.round(state.speed) + ' km/h';
  document.getElementById('rpmVal').textContent = Math.round(state.rpm);

  let fuelLabel;
  if (state.fuel > 75) fuelLabel = 'F';
  else if (state.fuel > 50) fuelLabel = '3/4';
  else if (state.fuel > 25) fuelLabel = '1/2';
  else if (state.fuel > 10) fuelLabel = '1/4';
  else fuelLabel = 'E';
  document.getElementById('fuelVal').textContent = fuelLabel;

  let tempLabel;
  if (state.temp > 140) tempLabel = 'H';
  else if (state.temp > 110) tempLabel = 'Hot';
  else if (state.temp < 60) tempLabel = 'C';
  else tempLabel = Math.round(state.temp) + '°C';
  document.getElementById('tempVal').textContent = tempLabel;

  let battLabel;
  if (state.batt > 14.5) battLabel = 'H';
  else if (state.batt < 11) battLabel = 'L';
  else battLabel = state.batt.toFixed(1) + 'V';
  document.getElementById('battVal').textContent = battLabel;
}

// ============================================================
// Main render loop
// ============================================================

function render(timestamp) {
  if (!lastTime) lastTime = timestamp;
  const dt = timestamp - lastTime;
  lastTime = timestamp;

  // Startup sweep animation
  if (!sweepDone) {
    sweepAnim += dt * 0.0008;
    if (sweepAnim >= 1) { sweepDone = true; sweepAnim = 1; }
    // Smooth sweep: fast up, slight overshoot, settle back
    let sv;
    if (sweepAnim < 0.35) {
      sv = Math.pow(sweepAnim / 0.35, 0.6); // ease out
    } else if (sweepAnim < 0.55) {
      // Overshoot past max
      const t = (sweepAnim - 0.35) / 0.2;
      sv = 1.0 + t * 0.08; // 8% overshoot
    } else {
      // Settle back to 0 with damping
      const t = (sweepAnim - 0.55) / 0.45;
      sv = 1.08 * (1 - t) * (1 - t);
    }
    state.speed = Math.min(sv * 240, 240);
    state.rpm = sv * 8000;
    state.fuel = Math.min(sv, 1);
    state.temp = Math.min(sv * 160, 160);
    state.batt = 8 + sv * 8;
    updateSliders();
    if (sweepDone) {
      state.speed = 0; state.rpm = 0; state.fuel = 50;
      state.temp = 90; state.batt = 13.0;
      updateSliders();
    }
  }

  // Self-test animation (triggered when ignition turns on)
  if (selfTestActive) {
    selfTestTimer += dt;
    const cycleT = (selfTestTimer % 1200) / 1200;
    if (cycleT < 0.65) {
      // Blink turn signals during self-test
      state._leftTurn = Math.floor(selfTestTimer / 200) % 2 === 0;
      state._rightTurn = Math.floor(selfTestTimer / 200) % 2 === 0;
    } else {
      // All off
      state._leftTurn = false;
      state._rightTurn = false;
    }
    if (selfTestTimer >= 1200) {
      selfTestActive = false;
      selfTestTimer = 0;
      state._leftTurn = false;
      state._rightTurn = false;
    }
  }

  frameCount++;
  if (timestamp - fpsTime >= 1000) {
    fps = frameCount;
    frameCount = 0;
    fpsTime = timestamp;
    document.getElementById('fpsDisplay').textContent = fps;
  }

  updateState(dt);

  const t = T();
  ctx.clearRect(0, 0, W, H);

  // Background subtle gradient
  const bgGrad = ctx.createRadialGradient(W/2, H*0.35, 0, W/2, H*0.35, W*0.6);
  bgGrad.addColorStop(0, 'rgba(20,20,40,0.3)');
  bgGrad.addColorStop(1, 'rgba(0,0,0,0)');
  ctx.fillStyle = bgGrad;
  ctx.fillRect(0, 0, W, H);

  // Two main dials - speedometer left, tachometer right
  const dialR = Math.min(W, H) * config.layout.dialRadius;
  const dialS = W * config.layout.dialSpacing;
  const speedoCX = W/2 - dialS/2;
  const tachCX = W/2 + dialS/2;
  const dialCY = H * config.layout.dialY;

  drawDial(speedoCX, dialCY, dialR, config.speedometer, state.speed, 'SPEED', 'km/h', config.speedometer.redlineStart, showDigital, true);
  drawDial(tachCX, dialCY, dialR, config.tachometer, state.rpm, 'TACHOMETER', '', config.tachometer.redlineStart, showDigital, true);

  // Center display between dials
  drawCenterDisplay();

  drawWarnings();
  drawBottomPanel();

  requestAnimationFrame(render);
}

// ============================================================
// Event handlers
// ============================================================

// Sliders
['speedSlider','rpmSlider','fuelSlider','tempSlider','battSlider'].forEach(id => {
  document.getElementById(id).addEventListener('input', () => {
    if (currentScenario !== 'manual') {
      currentScenario = 'manual';
      playing = false;
      document.querySelectorAll('.scenario-btns button').forEach(b => b.classList.remove('active'));
      document.getElementById('playBtn').textContent = 'Play';
      document.getElementById('scenarioName').textContent = 'Manual';
    }
    updateDisplays();
  });
});

// Scenarios
document.querySelectorAll('.scenario-btns button').forEach(btn => {
  btn.addEventListener('click', () => {
    document.querySelectorAll('.scenario-btns button').forEach(b => b.classList.remove('active'));
    btn.classList.add('active');
    currentScenario = btn.dataset.scenario;
    playing = false;
    scenarioStep = 0;
    scenarioTimer = 0;
    document.getElementById('playBtn').textContent = 'Play';
    document.getElementById('scenarioName').textContent = currentScenario;
    state.speed = 0;
    state.rpm = 0;
    state.fuel = 50;
    state.temp = 90;
    state.batt = 13.0;
    updateSliders();
  });
});

document.getElementById('playBtn').addEventListener('click', () => {
  if (currentScenario === 'manual') return;
  playing = !playing;
  if (playing) {
    const steps = getScenario(currentScenario);
    if (scenarioStep >= (steps ? steps.length : 0)) {
      scenarioStep = 0;
      scenarioTimer = 0;
    }
    document.getElementById('playBtn').textContent = 'Pause';
    document.getElementById('scenarioName').textContent = currentScenario;
  } else {
    document.getElementById('playBtn').textContent = 'Play';
  }
});

// Toggles
document.getElementById('togDigital').addEventListener('click', function() {
  showDigital = !showDigital;
  this.classList.toggle('on', showDigital);
});

document.getElementById('togWarnings').addEventListener('click', function() {
  showWarnings = !showWarnings;
  this.classList.toggle('on', showWarnings);
});

document.getElementById('togPanel').addEventListener('click', function() {
  showPanel = !showPanel;
  this.classList.toggle('on', showPanel);
});

// Themes
document.querySelectorAll('.theme-btns button').forEach(btn => {
  btn.addEventListener('click', () => {
    document.querySelectorAll('.theme-btns button').forEach(b => b.classList.remove('active'));
    btn.classList.add('active');
    currentTheme = btn.dataset.theme;
    applyTheme();
  });
});

// Ignition control
document.getElementById('btnIgnition').addEventListener('click', function() {
  ignitionOn = !ignitionOn;
  this.textContent = ignitionOn ? 'Ignition Off' : 'Ignition On';
  this.classList.toggle('paused', !ignitionOn);

  const btnEngine = document.getElementById('btnEngine');
  btnEngine.disabled = !ignitionOn;

  if (ignitionOn) {
    // Self-test sequence
    selfTestActive = true;
    selfTestTimer = 0;
    state._leftTurn = true;
    state._rightTurn = true;
  } else {
    engineOn = false;
    btnEngine.textContent = 'Start Engine';
    btnEngine.classList.remove('paused');
    btnEngine.classList.add('paused');
    state._leftTurn = false;
    state._rightTurn = false;
  }
});

// Engine start/stop
document.getElementById('btnEngine').addEventListener('click', function() {
  if (!ignitionOn) return;
  engineOn = !engineOn;
  this.textContent = engineOn ? 'Stop Engine' : 'Start Engine';
  this.classList.toggle('paused', !engineOn);

  if (engineOn) {
    state.rpm = 800; // Idle RPM
    state.batt = 13.8;
    state.speed = 0;
    selfTestTimer = 0; // For engine simulation timing
  } else {
    state.rpm = 0;
    state.speed = 0;
    state.mpg = 0;
  }
});

// Turn signal blinkers
function startTurnSignal(side) {
  if (turnSignalInterval) clearInterval(turnSignalInterval);
  let state_val = true;
  document.getElementById('btnLeftTurn').classList.toggle('play-btn', side === 'left' && state_val);
  document.getElementById('btnRightTurn').classList.toggle('play-btn', side === 'right' && state_val);
  turnSignalInterval = setInterval(() => {
    state_val = !state_val;
    if (side === 'left') {
      state._leftTurn = state_val;
      document.getElementById('btnLeftTurn').classList.toggle('play-btn', state_val);
    } else {
      state._rightTurn = state_val;
      document.getElementById('btnRightTurn').classList.toggle('play-btn', state_val);
    }
  }, 200);
}
document.getElementById('btnLeftTurn').addEventListener('mousedown', () => startTurnSignal('left'));
document.getElementById('btnLeftTurn').addEventListener('mouseup', () => { state._leftTurn = false; document.getElementById('btnLeftTurn').classList.remove('play-btn'); if(turnSignalInterval) clearInterval(turnSignalInterval); });
document.getElementById('btnLeftTurn').addEventListener('mouseleave', () => { state._leftTurn = false; document.getElementById('btnLeftTurn').classList.remove('play-btn'); if(turnSignalInterval) clearInterval(turnSignalInterval); });
document.getElementById('btnRightTurn').addEventListener('mousedown', () => startTurnSignal('right'));
document.getElementById('btnRightTurn').addEventListener('mouseup', () => { state._rightTurn = false; document.getElementById('btnRightTurn').classList.remove('play-btn'); if(turnSignalInterval) clearInterval(turnSignalInterval); });
document.getElementById('btnRightTurn').addEventListener('mouseleave', () => { state._rightTurn = false; document.getElementById('btnRightTurn').classList.remove('play-btn'); if(turnSignalInterval) clearInterval(turnSignalInterval); });

function applyTheme() {
  const t = T();
  document.documentElement.style.setProperty('--bg', t.bg);
  document.documentElement.style.setProperty('--panel', t.panel);
  document.documentElement.style.setProperty('--border', t.border);
  document.documentElement.style.setProperty('--text', t.text);
  document.documentElement.style.setProperty('--text2', t.text2);
  document.documentElement.style.setProperty('--text3', t.text3);
  document.documentElement.style.setProperty('--accent', t.accent);
  document.documentElement.style.setProperty('--needle', t.needle);
  document.documentElement.style.setProperty('--redline', t.redline);
  document.documentElement.style.setProperty('--green', t.green);
}

// ============================================================
// Polyfill roundRect
// ============================================================

if (!ctx.roundRect) {
  CanvasRenderingContext2D.prototype.roundRect = function(x, y, w, h, r) {
    if (typeof r === 'number') r = [r,r,r,r];
    this.moveTo(x + r[0], y);
    this.lineTo(x + w - r[1], y);
    this.quadraticCurveTo(x + w, y, x + w, y + r[1]);
    this.lineTo(x + w, y + h - r[2]);
    this.quadraticCurveTo(x + w, y + h, x + w - r[2], y + h);
    this.lineTo(x + r[3], y + h);
    this.quadraticCurveTo(x, y + h, x, y + h - r[3]);
    this.lineTo(x, y + r[0]);
    this.quadraticCurveTo(x, y, x + r[0], y);
    this.closePath();
  };
}

// ============================================================
// Load config and start
// ============================================================

document.addEventListener('DOMContentLoaded', () => {
fetch('config.json')
    .then(r => r.json())
    .then(cfg => {
    config = cfg;
    initCanvas();
    updateDisplays();
    requestAnimationFrame(render);
    })
    .catch(() => {
    // Fallback: use default config
    config = {
      display: { width: W, height: H, dpi: 96 },
      layout: { style: 'side-by-side', dialRadius: 0.22, dialSpacing: 0.28, dialY: 0.34, bottomPanelY: 0.72, bottomPanelH: 140, warningsY: 0.66 },
      speedometer: { maxSpeed: 240, unit: 'km/h', redlineStart: 220, showDigital: true, showNeedle: true, arcDegrees: 270, tickNumbers: [0,20,40,60,80,100,120,140,160,180,200,220,240] },
      tachometer: { maxRPM: 8000, redlineStart: 6500, scaleLabel: 'x1000 RPM', showDigital: true, showNeedle: true, arcDegrees: 270, tickNumbers: [0,1000,2000,3000,4000,5000,6000,6500,7000,7500,8000] },
      scenarios: {
        idle: [{speed:0,rpm:800,fuel:75,temp:90,batt:12.8,duration:3000}],
        accelerate: [
            {speed:20,rpm:1200,fuel:75,temp:92,batt:13,duration:3000},
            {speed:40,rpm:2400,fuel:73,temp:93,batt:13.2,duration:3000},
            {speed:60,rpm:3600,fuel:70,temp:94,batt:13.5,duration:3000},
            {speed:80,rpm:4800,fuel:67,temp:95,batt:13.8,duration:3000},
            {speed:100,rpm:6000,fuel:65,temp:96,batt:14,duration:3000},
            {speed:120,rpm:7000,fuel:62,temp:97,batt:14.2,duration:3000},
            {speed:140,rpm:7500,fuel:60,temp:98,batt:14,duration:3000},
            {speed:160,rpm:8000,fuel:58,temp:99,batt:13.8,duration:3000},
            {speed:140,rpm:7000,fuel:60,temp:98,batt:13.5,duration:3000},
            {speed:100,rpm:5000,fuel:63,temp:96,batt:13.2,duration:3000},
            {speed:60,rpm:3000,fuel:67,temp:95,batt:13,duration:3000},
            {speed:0,rpm:800,fuel:70,temp:93,batt:12.8,duration:3000}
          ],
        cruise: [{speed:120,rpm:3200,fuel:65,temp:95,batt:13.8,duration:10000}],
        hardbrake: [
            {speed:140,rpm:4000,fuel:50,temp:96,batt:13.5,duration:2000},
            {speed:100,rpm:2500,fuel:50,temp:96,batt:13.6,duration:2000},
            {speed:60,rpm:1500,fuel:50,temp:96,batt:13.7,duration:2000},
            {speed:20,rpm:900,fuel:50,temp:96,batt:13.8,duration:2000},
            {speed:0,rpm:800,fuel:50,temp:96,batt:13.8,duration:3000}
          ],
        redline: [
            {speed:100,rpm:5000,fuel:50,temp:92,batt:13.5,duration:2000},
            {speed:100,rpm:6000,fuel:50,temp:94,batt:13.5,duration:2000},
            {speed:100,rpm:7000,fuel:50,temp:96,batt:13.5,duration:2000},
            {speed:100,rpm:7500,fuel:50,temp:97,batt:13.5,duration:2000},
            {speed:100,rpm:8000,fuel:50,temp:98,batt:13.5,duration:2000},
            {speed:100,rpm:7000,fuel:50,temp:96,batt:13.5,duration:2000},
            {speed:100,rpm:5000,fuel:50,temp:94,batt:13.5,duration:2000}
          ],
        lowfuel: [
            {speed:40,rpm:2400,fuel:90,temp:90,batt:13,duration:3000},
            {speed:40,rpm:2400,fuel:50,temp:91,batt:13,duration:3000},
            {speed:40,rpm:2400,fuel:20,temp:92,batt:13,duration:3000},
            {speed:40,rpm:2400,fuel:10,temp:93,batt:13,duration:5000}
          ]
        }
      };
    initCanvas();
    updateDisplays();
    requestAnimationFrame(render);
    });
});

