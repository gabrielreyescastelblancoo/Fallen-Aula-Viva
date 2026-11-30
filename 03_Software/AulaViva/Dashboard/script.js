const $ = (selector, scope = document) => scope.querySelector(selector);
const $$ = (selector, scope = document) => [...scope.querySelectorAll(selector)];

const state = {
  temperature: 24.5,
  humidity: 58,
  esp32Address: localStorage.getItem("aulavivaEsp32Address") || "",
  co2: null,
  pressure: null,
  pm1: null,
  pm25: null,
  pm10: null,
  hardwareConnected: false,
  hardwareHasData: false,
  apiWasConnected: false,
  pollInFlight: false,
  liveHistoryStarted: false,
  sensorStatus: {},
  history: [],
  chartRange: 1,
  autoUpdate: true
};

function clamp(value, min, max) {
  return Math.max(min, Math.min(max, value));
}

function clearHardwareReadings(sourceText = "Awaiting ESP32") {
  for (const key of ["temperature", "humidity", "co2", "pressure", "pm1", "pm25", "pm10"]) {
    state[key] = null;
  }
  const ids = [
    "temperature", "humidity", "airQuality", "sideTemperature", "sideHumidity",
    "sideAir", "sidePressure", "environmentPressure", "sidePm1", "environmentPm1",
    "sidePm25", "environmentPm25", "sidePm10", "environmentPm10"
  ];
  for (const id of ids) {
    const element = document.getElementById(id);
    if (element) element.textContent = "—";
  }
  for (const id of ["temperatureSource", "humiditySource", "airSource", "pressureSource",
    "pm1Source", "pm25Source", "pm10Source"]) {
    const element = document.getElementById(id);
    if (element) element.textContent = sourceText;
  }
}

function initializeHistory() {
  if (state.esp32Address) {
    clearHardwareReadings();
    state.history = [];
    return;
  }
  const now = Date.now();
  for (let i = 60; i >= 0; i--) {
    const phase = (60 - i) / 60 * Math.PI * 2;
    state.history.push({
      time: now - i * 60 * 1000,
      temperature: 24.1 + Math.sin(phase * 1.6) * 0.7 + Math.random() * 0.2,
      humidity: 58 + Math.sin(phase) * 2.2 + Math.random() * 0.5
    });
  }
}

function updateClock() {
  const now = new Date();
  $("#clock").textContent = now.toLocaleTimeString([], {
    hour: "2-digit",
    minute: "2-digit",
    second: "2-digit",
    hour12: false
  });
  $("#date").textContent = now.toLocaleDateString("en-US", {
    day: "numeric",
    month: "long",
    year: "numeric"
  });
  $("#lastUpdate").textContent = now.toLocaleTimeString([], {
    hour: "2-digit",
    minute: "2-digit",
    second: "2-digit",
    hour12: false
  });
}

function updateReadings() {
  if (state.hardwareConnected || state.apiWasConnected || state.esp32Address) {
    updateClock();
    drawChart();
    return;
  }
  state.temperature = clamp(state.temperature + (Math.random() - 0.5) * 0.28, 20.5, 29.5);
  state.humidity = clamp(state.humidity + (Math.random() - 0.5) * 0.58, 38, 62);

  state.history.push({
    time: Date.now(),
    temperature: state.temperature,
    humidity: state.humidity
  });
  if (state.history.length > 1440) state.history.shift();

  $("#temperature").textContent = state.temperature.toFixed(1);
  $("#humidity").textContent = Math.round(state.humidity);
  $("#sideTemperature").textContent = `${state.temperature.toFixed(1)} °C`;
  $("#sideHumidity").textContent = `${Math.round(state.humidity)}%`;
  $("#environmentTemp").textContent = `${state.temperature.toFixed(1)} °C`;
  $("#environmentHumidity").textContent = `${Math.round(state.humidity)}%`;
  updateClock();
  drawChart();
  drawHistoryChart();
  updateAlerts();
}

function updateSensorRegister(setText, ages = {}, fallback = "Awaiting ESP32") {
  const statusLabels = {
    ready: "Ready",
    initializing: "Initializing",
    stopped: "Stopped",
    no_valid_data: "No valid data",
    not_initialized: "Not initialized"
  };

  const sensors = [
    {
      key: "scd41",
      ids: ["scd41", "sensorScd41"],
      readings: [["co2", "CO₂", " ppm"]]
    },
    {
      key: "bme280",
      ids: ["bme280", "sensorBme280"],
      readings: [
        ["temperature", "Temperature", " °C"],
        ["humidity", "Humidity", "%"],
        ["pressure", "Pressure", " hPa"]
      ]
    },
    {
      key: "pms5003",
      ids: ["pms5003", "sensorPms5003"],
      readings: [
        ["pm1", "PM1.0", " µg/m³"],
        ["pm25", "PM2.5", " µg/m³"],
        ["pm10", "PM10", " µg/m³"]
      ]
    }
  ];

  for (const sensor of sensors) {
    const rawStatus = state.sensorStatus?.[sensor.key];
    const status = statusLabels[rawStatus] || fallback;
    const available = [];

    for (const [key, label, unit] of sensor.readings) {
      const value = state[key];
      if (typeof value === "number" && Number.isFinite(value)) {
        const formatted = key === "temperature" || key === "pressure"
          ? value.toFixed(1)
          : Math.round(value);
        available.push(`${label}: ${formatted}${unit}`);
      }
    }

    const ageKeys = sensor.key === "scd41"
      ? ["co2", "scd41_temperature", "scd41_humidity"]
      : sensor.key === "bme280"
        ? ["temperature", "humidity", "pressure"]
        : ["pm1", "pm25", "pm10"];

    const validAges = ageKeys
      .map(key => ages[key])
      .filter(age => typeof age === "number" && age >= 0);

    const oldestAge = validAges.length
      ? Math.floor(Math.max(...validAges) / 1000)
      : null;

    for (const prefix of sensor.ids) {
      setText(`${prefix}Status`, status);
      setText(
        `${prefix}Data`,
        available.length ? available.join(" · ") : "No valid data"
      );

      if (prefix === "scd41" || prefix === "bme280" || prefix === "pms5003") {
        setText(
          `${prefix}Updated`,
          oldestAge === null ? "—" : `${oldestAge}s ago`
        );
      }
    }
  }
}
async function pollEnvironmentalApi() {
  if (state.pollInFlight) return;
  state.pollInFlight = true;
  const controller = new AbortController();
  const timeoutId = setTimeout(() => controller.abort(), 4000);
  const setText = (id, value) => {
    const element = document.getElementById(id);
    if (element) element.textContent = value;
  };

  const fields = [
    ["temperature", "temperature", "°C", 1],
    ["humidity", "humidity", "%", 0],
    ["co2", "co2", "ppm", 0],
    ["pressure", "pressure", "hPa", 1],
    ["pm1", "pm1", "µg/m³", 0],
    ["pm25", "pm25", "µg/m³", 0],
    ["pm10", "pm10", "µg/m³", 0]
  ];

  try {
    if (!state.esp32Address) {
      state.hardwareConnected = false;
      state.hardwareHasData = false;
      setText("connectionStatus", "SIMULATION / NO LINK");
      setText("systemStatus", "Waiting for ESP32 address");
      updateSensorRegister(setText, {}, "Awaiting ESP32");
      return;
    }

    const requestAddress = state.esp32Address;
    const endpoint = `${requestAddress.replace(/\/$/, "")}/api/environment`;

    const response = await fetch(endpoint, { cache: "no-store", signal: controller.signal });

    // 503 is expected when the ESP32 is reachable but has no valid readings.
    if (!response.ok && response.status !== 503) {
      throw new Error(`API HTTP ${response.status}`);
    }

    const payload = await response.json();
    if (requestAddress !== state.esp32Address) return;
    if (!payload || !Number.isInteger(payload.timestamp_ms) ||
        payload.timestamp_ms < 0 || payload.timestamp_ms > 0xFFFFFFFF ||
        !payload.measurements ||
        typeof payload.measurements !== "object" ||
        Array.isArray(payload.measurements) ||
        !payload.sensor_status || typeof payload.sensor_status !== "object" ||
        Array.isArray(payload.sensor_status) ||
        !payload.measurement_age_ms || typeof payload.measurement_age_ms !== "object" ||
        Array.isArray(payload.measurement_age_ms)) {
      throw new Error("Invalid environmental API payload");
    }

    state.hardwareConnected = true;
    state.apiWasConnected = true;
    state.sensorStatus = payload.sensor_status;

    const measurements = payload.measurements;
    const ages = payload.measurement_age_ms;
    const maximumAgeMs = {
      temperature: 30000, humidity: 30000, pressure: 30000,
      co2: 15000, pm1: 15000, pm25: 15000, pm10: 15000
    };
    let validCount = 0;

    for (const [key, stateKey, unit, decimals] of fields) {
      const value = measurements[key];
      const age = ages[key];
      const valid = typeof value === "number" &&
        Number.isFinite(value) &&
        typeof age === "number" &&
        Number.isFinite(age) &&
        age >= 0 &&
        age <= maximumAgeMs[key];

      state[stateKey] = valid ? value : null;

      if (valid) validCount++;

      const formatted = valid
        ? `${decimals ? value.toFixed(decimals) : Math.round(value)} ${unit}`
        : "—";

      const displayIds = {
        temperature: ["temperature", "sideTemperature", "environmentTemp"],
        humidity: ["humidity", "sideHumidity", "environmentHumidity"],
        co2: ["airQuality", "sideAir"],
        pressure: ["sidePressure", "environmentPressure"],
        pm1: ["sidePm1", "environmentPm1"],
        pm25: ["sidePm25", "environmentPm25"],
        pm10: ["sidePm10", "environmentPm10"]
      };

      for (const id of displayIds[key] || []) {
        let displayValue = formatted;
        if (key === "humidity" && valid) {
          displayValue = `${Math.round(value)}%`;
        }
        if (key === "co2" && valid) {
          displayValue = `${Math.round(value)} ppm CO₂`;
        }
        setText(id, displayValue);
      }

      const sourceIds = {
        temperature: "temperatureSource",
        humidity: "humiditySource",
        co2: "airSource",
        pressure: "pressureSource",
        pm1: "pm1Source",
        pm25: "pm25Source",
        pm10: "pm10Source"
      };

      const ageText = valid ? ` · ${Math.floor(age / 1000)}s old` : "";
      setText(
        sourceIds[key],
        valid ? `Hardware reading${ageText}` : "No valid reading"
      );
    }

    updateSensorRegister(setText, ages);
    state.hardwareHasData = validCount > 0;

    const reportingSensors = [
      typeof state.co2 === "number" && Number.isFinite(state.co2),
      [state.temperature, state.humidity, state.pressure]
        .some(value => typeof value === "number" && Number.isFinite(value)),
      [state.pm1, state.pm25, state.pm10]
        .some(value => typeof value === "number" && Number.isFinite(value))
    ].filter(Boolean).length;

    setText("sensorReportingCount", reportingSensors);
    setText(
      "temperatureMode",
      typeof state.temperature === "number" ? "Hardware reading" : "No valid reading"
    );
    setText(
      "humidityMode",
      typeof state.humidity === "number" ? "Hardware reading" : "No valid reading"
    );

    if (state.hardwareHasData) {
      if (!state.liveHistoryStarted) {
        state.history = [];
        state.liveHistoryStarted = true;
      }
      if (typeof state.temperature === "number" &&
          typeof state.humidity === "number") {
        state.history.push({
          time: Date.now(),
          temperature: state.temperature,
          humidity: state.humidity
        });
        if (state.history.length > 1440) state.history.shift();
      }

      setText("connectionStatus", "HARDWARE / LINKED");
      setText("systemStatus", "Live sensor data");
    } else {
      setText("connectionStatus", "HARDWARE / LINKED");
      setText("systemStatus", "ESP32 reachable · no valid readings");
    }

    updateClock();
    drawChart();
    drawHistoryChart();
    updateAlerts();
  } catch (error) {
    state.hardwareConnected = false;
    state.hardwareHasData = false;

    setText("connectionStatus", "HARDWARE / UNREACHABLE");
    setText("systemStatus", "Hardware unreachable");
    state.sensorStatus = {};
    updateSensorRegister(setText, {}, "ESP32 unreachable");

    if (state.apiWasConnected || state.esp32Address) {
      for (const [key, stateKey] of fields) {
        state[stateKey] = null;
      }

      for (const id of [
        "temperature", "humidity", "airQuality",
        "sideTemperature", "sideHumidity", "sideAir",
        "sidePressure", "environmentPressure",
        "sidePm1", "environmentPm1",
        "sidePm25", "environmentPm25",
        "sidePm10", "environmentPm10"
      ]) {
        setText(id, "—");
      }

      for (const id of [
        "temperatureSource", "humiditySource", "airSource",
        "pressureSource", "pm1Source", "pm25Source", "pm10Source"
      ]) {
        setText(id, "No connection");
      }

      updateAlerts();
      drawChart();
      drawHistoryChart();
    }
  } finally {
    clearTimeout(timeoutId);
    state.pollInFlight = false;
  }
}
function getChartData() {
  const cutoff = Date.now() - state.chartRange * 60 * 60 * 1000;
  let data = state.history.filter(point => point.time >= cutoff);
  if (data.length < 2) data = state.history.slice(-60);
  return data;
}

function drawOnCanvas(canvas, key, label) {
  if (!canvas) return;
  const rect = canvas.getBoundingClientRect();
  if (!rect.width || !rect.height) return;

  const dpr = window.devicePixelRatio || 1;
  canvas.width = rect.width * dpr;
  canvas.height = rect.height * dpr;
  const ctx = canvas.getContext("2d");
  ctx.setTransform(dpr, 0, 0, dpr, 0, 0);

  const width = rect.width;
  const height = rect.height;
  const left = 42;
  const right = 12;
  const top = 12;
  const bottom = 24;
  ctx.clearRect(0, 0, width, height);

  ctx.strokeStyle = "#D8D1CB";
  ctx.fillStyle = "#716B67";
  ctx.lineWidth = 1;
  ctx.font = '9px "Merriweather", Georgia, serif';

  for (let i = 0; i <= 4; i++) {
    const y = top + i * (height - top - bottom) / 4;
    ctx.beginPath();
    ctx.moveTo(left, y);
    ctx.lineTo(width - right, y);
    ctx.stroke();
    const value = key === "temperature" ? 30 - i * 4 : 70 - i * 10;
    ctx.fillText(String(value), 8, y + 3);
  }
  for (let i = 0; i <= 4; i++) {
    const x = left + i * (width - left - right) / 4;
    ctx.beginPath();
    ctx.moveTo(x, top);
    ctx.lineTo(x, height - bottom);
    ctx.stroke();
  }

  const data = getChartData();
  canvas.chartData = data;
  if (data.length < 2) return;
  const step = (width - left - right) / (data.length - 1);
  const min = key === "temperature" ? 18 : 30;
  const max = key === "temperature" ? 34 : 80;

  ctx.beginPath();
  ctx.strokeStyle = "#922B36";
  ctx.lineWidth = 1.5;
  data.forEach((point, index) => {
    const x = left + index * step;
    const y = height - bottom - ((point[key] - min) / (max - min)) * (height - top - bottom);
    if (index === 0) ctx.moveTo(x, y);
    else ctx.lineTo(x, y);
  });
  ctx.stroke();
  canvas.chartStep = step;
  canvas.chartLeft = left;
}

function drawChart() {
  drawOnCanvas($("#environmentChart"), "temperature");
  $("#chartUnit").textContent = "Temperature / °C";
  $("#chartStart").textContent =
    state.chartRange === 1 ? "Previous 60 minutes" :
    state.chartRange === 6 ? "Previous 6 hours" : "Previous 24 hours";
}

function drawHistoryChart() {
  drawOnCanvas($("#historyChart"), "temperature");
}

function setupChartTooltip() {
  const canvas = $("#environmentChart");
  const tooltip = $("#chartTooltip");
  if (!canvas) return;
  canvas.addEventListener("mousemove", event => {
    if (!canvas.chartData?.length) return;
    const rect = canvas.getBoundingClientRect();
    const x = event.clientX - rect.left;
    const index = clamp(Math.round((x - canvas.chartLeft) / canvas.chartStep), 0, canvas.chartData.length - 1);
    const point = canvas.chartData[index];
    const time = new Date(point.time).toLocaleTimeString([], { hour: "2-digit", minute: "2-digit" });
    tooltip.innerHTML = `${time}<br>${point.temperature.toFixed(1)} °C<br>${Math.round(point.humidity)}%`;
    tooltip.style.display = "block";
    tooltip.style.left = `${clamp(x + 8, 8, rect.width - 116)}px`;
    tooltip.style.top = "12px";
  });
  canvas.addEventListener("mouseleave", () => tooltip.style.display = "none");
}

function updateAlerts() {
  const alerts = [];
  const hasTemperature = typeof state.temperature === "number" &&
    Number.isFinite(state.temperature);
  const hasHumidity = typeof state.humidity === "number" &&
    Number.isFinite(state.humidity);

  if (hasTemperature &&
      (state.temperature < 20 || state.temperature > 26)) {
    alerts.push({
      marker: "warning",
      title: "Temperature outside reference range",
      text: `${state.temperature.toFixed(1)} °C is outside the 20–26 °C demonstration range.`,
      time: "Now"
    });
  }

  if (hasHumidity &&
      (state.humidity < 40 || state.humidity > 60)) {
    alerts.push({
      marker: "warning",
      title: "Humidity outside reference range",
      text: `${Math.round(state.humidity)}% is outside the 40–60% demonstration range.`,
      time: "Now"
    });
  }

  if (!alerts.length) {
    let title;
    let text;

    if (state.hardwareConnected && state.hardwareHasData) {
      title = "Live monitoring";
      text = "No readings are outside the configured demonstration ranges.";
    } else if (state.hardwareConnected) {
      title = "ESP32 connected · no valid readings";
      text = "Waiting for valid sensor measurements.";
    } else if (state.esp32Address || state.apiWasConnected) {
      title = "ESP32 unavailable";
      text = "Live measurements are unavailable. Check the ESP32 connection.";
    } else {
      title = "Simulation active";
      text = "Displayed readings are examples, not sensor measurements.";
    }

    alerts.push({
      marker: "normal",
      title,
      text,
      time: "Now"
    });
  }

  $("#alertCount").textContent = alerts.filter(
    alert => alert.marker === "warning"
  ).length;

  const html = alerts.map(alert => `
    <article>
      <time>${alert.time}</time>
      <span class="marker ${alert.marker}"></span>
      <div><h3>${alert.title}</h3><p>${alert.text}</p></div>
    </article>`).join("");

  $("#alertList").innerHTML = html;
  $("#standaloneAlerts").innerHTML = html;
}

function navigate(viewName) {
  $$(".nav-link[data-view]").forEach(link => link.classList.toggle("active", link.dataset.view === viewName));
  const viewIds = {
    overview: "overview",
    environment: "environmentView",
    sensors: "sensorsView",
    alerts: "alertsView",
    history: "historyView"
  };
  $$(".view").forEach(view => view.classList.remove("active"));
  $("#" + viewIds[viewName]).classList.add("active");
  window.scrollTo({ top: 0, behavior: "auto" });
  if (viewName === "overview") requestAnimationFrame(drawChart);
  if (viewName === "history") requestAnimationFrame(drawHistoryChart);
}

function showToast(message) {
  const toast = $("#toast");
  toast.textContent = message;
  toast.classList.add("show");
  clearTimeout(showToast.timer);
  showToast.timer = setTimeout(() => toast.classList.remove("show"), 2200);
}

function setupInteractions() {
  $$(".nav-link[data-view]").forEach(link => {
    link.addEventListener("click", () => navigate(link.dataset.view));
  });
  $("[data-open-alerts]").addEventListener("click", () => navigate("alerts"));
  $("#settingsButton").addEventListener("click", () => $("#settingsModal").hidden = false);
  $("#closeSettings").addEventListener("click", () => $("#settingsModal").hidden = true);
  $("#settingsModal").addEventListener("click", event => {
    if (event.target === $("#settingsModal")) $("#settingsModal").hidden = true;
  });
  $("#saveSettings").addEventListener("click", () => {
    state.autoUpdate = $("#autoUpdate").checked;
    document.body.classList.toggle("reduce-motion", $("#reduceMotion").checked);
    const address = $("#esp32Address").value.trim();
    state.esp32Address = address;
    state.hardwareConnected = false;
    state.hardwareHasData = false;
    state.apiWasConnected = false;
    state.sensorStatus = {};
    state.history = [];
    state.liveHistoryStarted = false;
    if (address) {
      clearHardwareReadings();
      localStorage.setItem("aulavivaEsp32Address", address);
      pollEnvironmentalApi();
    } else {
      localStorage.removeItem("aulavivaEsp32Address");
      state.temperature = 24.5;
      state.humidity = 58;
      state.co2 = state.pressure = state.pm1 = state.pm25 = state.pm10 = null;
      initializeHistory();
      updateReadings();
    }
    $("#settingsModal").hidden = true;
    showToast("Settings saved");
  });

  $$("#rangeSelector button").forEach(button => {
    button.addEventListener("click", () => {
      $$("#rangeSelector button").forEach(item => item.classList.remove("active"));
      button.classList.add("active");
      state.chartRange = Number(button.dataset.range);
      drawChart();
    });
  });
}

initializeHistory();
setupInteractions();
setupChartTooltip();
updateClock();
updateReadings();
if (state.esp32Address) $("#esp32Address").value = state.esp32Address;
pollEnvironmentalApi();
setInterval(updateClock, 1000);
setInterval(() => {
  if (state.autoUpdate) updateReadings();
}, 5000);
setInterval(pollEnvironmentalApi, 5000);
window.addEventListener("resize", () => requestAnimationFrame(() => {
  drawChart();
  drawHistoryChart();
}));
