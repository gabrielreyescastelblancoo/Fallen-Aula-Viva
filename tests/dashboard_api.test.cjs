const test = require("node:test");
const assert = require("node:assert/strict");
const fs = require("node:fs");
const vm = require("node:vm");
const path = require("node:path");

const dashboardPath = path.join(__dirname, "../03_Software/AulaViva/Dashboard/script.js");
const source = fs.readFileSync(dashboardPath, "utf8");
const firmwareRoot = path.join(__dirname, "../03_Software/AulaViva/Firmware/src");
const httpFirmware = fs.readFileSync(path.join(firmwareRoot, "AulaViva.cpp"), "utf8");
const bleFirmware = fs.readFileSync(path.join(firmwareRoot, "BLECommunication.cpp"), "utf8");
const start = source.indexOf("async function pollEnvironmentalApi() {");
const end = source.indexOf("function getChartData()", start);
if (start < 0 || end < 0) throw new Error("Could not locate dashboard API polling function");
const pollerSource = source.slice(start, end);

function makeDashboard(responseOrError, overrides = {}) {
  const elements = new Map();
  const context = {
    state: {
      esp32Address: "http://esp32.local",
      hardwareConnected: false,
      hardwareHasData: false,
      apiWasConnected: false,
      liveHistoryStarted: false,
      sensorStatus: {},
      history: [],
      chartRange: 1,
      autoUpdate: true
    },
    document: { getElementById(id) {
      if (!elements.has(id)) elements.set(id, { textContent: "" });
      return elements.get(id);
    } },
    fetch: async (...args) => {
      if (typeof responseOrError === "function") return responseOrError(...args);
      if (responseOrError instanceof Error) throw responseOrError;
      return responseOrError;
    },
    AbortController,
    setTimeout,
    clearTimeout,
    Date,
    Math,
    Number,
    updateSensorRegister() {},
    updateClock() {},
    drawChart() {},
    drawHistoryChart() {},
    updateAlerts() {}
  };
  Object.assign(context, overrides);
  vm.createContext(context);
  vm.runInContext(`${pollerSource}\nglobalThis.poll = pollEnvironmentalApi;`, context);
  return { context, elements };
}

function payload(measurements, ages) {
  return { timestamp_ms: 1234, measurements, measurement_age_ms: ages, sensor_status: {} };
}

function assignedJsonKeys(sourceText, objectName) {
  return [...sourceText.matchAll(new RegExp(`${objectName}\\[\\"([^\\"]+)\\"\\]`, "g"))]
    .map(match => match[1]).sort();
}

test("HTTP and BLE firmware expose matching measurement/status/age API schemas", () => {
  assert.deepEqual(assignedJsonKeys(httpFirmware, "measurements"),
    assignedJsonKeys(bleFirmware, "measurements"));
  assert.deepEqual(assignedJsonKeys(httpFirmware, "statusJson"),
    assignedJsonKeys(bleFirmware, "status"));
  assert.deepEqual(assignedJsonKeys(httpFirmware, "age"),
    assignedJsonKeys(bleFirmware, "ages"));
  for (const key of ["timestamp_ms", "measurements", "sensor_status", "measurement_age_ms", "wifi_connected"]) {
    assert.match(httpFirmware, new RegExp(`\\[\\"${key}\\"\\]`));
    assert.match(bleFirmware, new RegExp(`\\[\\"${key}\\"\\]`));
  }
});

test("accepts fresh finite hardware readings and preserves partial availability", async () => {
  const p = payload({ temperature: 22.25, humidity: 51, co2: 600, pressure: null, pm1: 3, pm25: 4, pm10: 5 },
    { temperature: 1000, humidity: 2000, co2: 500, pressure: -1, pm1: 1000, pm25: 1000, pm10: 1000 });
  const { context, elements } = makeDashboard({ ok: true, status: 200, json: async () => p });
  await context.poll();
  assert.equal(context.state.temperature, 22.25);
  assert.equal(context.state.co2, 600);
  assert.equal(context.state.pressure, null);
  assert.equal(context.state.pm25, 4);
  assert.equal(context.state.hardwareConnected, true);
  assert.equal(context.state.hardwareHasData, true);
  assert.equal(elements.get("sensorReportingCount").textContent, 3);
});

test("rejects null, missing, non-finite and over-age measurements", async () => {
  const p = payload({ temperature: 21, humidity: null, co2: 700, pressure: "1012", pm1: 1, pm25: 2, pm10: 3 },
    { temperature: 30001, humidity: 100, co2: 15001, pressure: 100, pm1: 15001, pm25: 20000, pm10: 25000 });
  delete p.measurement_age_ms.pm10;
  const { context, elements } = makeDashboard({ ok: true, status: 200, json: async () => p });
  await context.poll();
  assert.equal(context.state.temperature, null);
  assert.equal(context.state.humidity, null);
  assert.equal(context.state.co2, null);
  assert.equal(context.state.pressure, null);
  assert.equal(context.state.pm10, null);
  assert.equal(context.state.pm1, null);
  assert.equal(context.state.hardwareConnected, true);
  assert.equal(context.state.hardwareHasData, false);
  assert.equal(elements.get("sensorReportingCount").textContent, 0,
    "stale particulate readings must not count as a reporting sensor");
});

test("treats HTTP 503 with a valid empty payload as connected without readings", async () => {
  const p = payload({ temperature: null }, { temperature: -1 });
  const { context } = makeDashboard({ ok: false, status: 503, json: async () => p });
  await context.poll();
  assert.equal(context.state.hardwareConnected, true);
  assert.equal(context.state.hardwareHasData, false);
});

test("clears live values after a disconnected ESP32 response", async () => {
  const { context } = makeDashboard(new Error("offline"));
  context.state.temperature = 23;
  context.state.pm25 = 10;
  await context.poll();
  assert.equal(context.state.hardwareConnected, false);
  assert.equal(context.state.hardwareHasData, false);
  assert.equal(context.state.temperature, null);
  assert.equal(context.state.pm25, null);
  assert.equal(context.state.pollInFlight, false);
});

test("rejects malformed measurement containers instead of reporting a healthy empty response", async () => {
  const { context } = makeDashboard({ ok: true, status: 200, json: async () => ({ measurements: [] }) });
  await context.poll();
  assert.equal(context.state.hardwareConnected, false);
  assert.equal(context.state.hardwareHasData, false);
  assert.equal(context.state.pollInFlight, false);
});

test("rejects missing or invalid device uptime timestamps and incomplete API envelopes", async () => {
  for (const mutate of [
    p => { delete p.timestamp_ms; },
    p => { p.timestamp_ms = -1; },
    p => { p.timestamp_ms = 0x100000000; },
    p => { p.timestamp_ms = "1234"; },
    p => { p.sensor_status = []; },
    p => { delete p.measurement_age_ms; }
  ]) {
    const p = payload({ temperature: 23 }, { temperature: 100 });
    mutate(p);
    const { context } = makeDashboard({ ok: true, status: 200, json: async () => p });
    await context.poll();
    assert.equal(context.state.hardwareConnected, false);
    assert.equal(context.state.hardwareHasData, false);
  }
});

test("ignores a delayed response from the previous ESP32 address", async () => {
  let release;
  const { context } = makeDashboard(() => new Promise(resolve => { release = resolve; }));
  const pending = context.poll();
  context.state.esp32Address = "http://new-esp32.local";
  release({ ok: true, status: 200, json: async () => payload({ temperature: 23 }, { temperature: 100 }) });
  await pending;
  assert.equal(context.state.hardwareConnected, false);
  assert.equal(context.state.temperature, undefined);
  assert.equal(context.state.pollInFlight, false);
});

test("recovers cleanly from a connection timeout", async () => {
  const { context } = makeDashboard((url, options) => {
    assert.equal(options.signal.aborted, true);
    return Promise.reject(new Error("aborted"));
  }, { setTimeout(callback) { callback(); return 1; } });
  await context.poll();
  assert.equal(context.state.hardwareConnected, false);
  assert.equal(context.state.pollInFlight, false);
});
