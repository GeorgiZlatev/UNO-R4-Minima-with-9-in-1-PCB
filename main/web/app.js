(() => {
  "use strict";

  const translations = {
    bg: {
      title: "Сензорно табло",
      subtitle: "Температура и влажност в реално време",
      settingsAria: "Настройки на интерфейса",
      languageLabel: "Език",
      themeLabel: "Тема",
      autoOption: "Автоматично",
      lightOption: "Светла",
      darkOption: "Тъмна",
      statusLoading: "Свързване…",
      statusOnline: "На линия",
      statusCheckSensor: "Провери DHT11",
      statusNoConnection: "Няма връзка",
      temperatureLabel: "Температура на въздуха",
      temperatureHint: "DHT11 · стъпка 1 °C · точност ±2 °C",
      humidityLabel: "Относителна влажност",
      humidityHint: "DHT11 · сензор на D4",
      lastUpdatedLabel: "Последно обновяване",
      waiting: "Изчакване",
      networkHint: "Отвори адреса на платката от устройство в същата Wi-Fi мрежа.",
      refresh: "Обнови сега",
      languageAria: "Език на интерфейса",
      themeAria: "Цветова тема",
      readingsAria: "Показания на сензорите",
      historyTitle: "Последните 10 минути",
      historyHint: "Историята се събира, докато таблото е отворено.",
      temperatureSeries: "Температура",
      humiditySeries: "Влажност",
      chartCollecting: "Събирам показания…",
      chartAria: "Графика за температурата и влажността през последните 10 минути",
      chartLegendAria: "Легенда на графиката"
    },
    en: {
      title: "Sensor dashboard",
      subtitle: "Live temperature and humidity",
      settingsAria: "Interface settings",
      languageLabel: "Language",
      themeLabel: "Theme",
      autoOption: "Automatic",
      lightOption: "Light",
      darkOption: "Dark",
      statusLoading: "Connecting…",
      statusOnline: "Online",
      statusCheckSensor: "Check DHT11",
      statusNoConnection: "Connection lost",
      temperatureLabel: "Air temperature",
      temperatureHint: "DHT11 · 1 °C resolution · ±2 °C accuracy",
      humidityLabel: "Relative humidity",
      humidityHint: "DHT11 · sensor on D4",
      lastUpdatedLabel: "Last updated",
      waiting: "Waiting",
      networkHint: "Open the board address from a device on the same Wi-Fi network.",
      refresh: "Refresh now",
      languageAria: "Interface language",
      themeAria: "Color theme",
      readingsAria: "Sensor readings",
      historyTitle: "Last 10 minutes",
      historyHint: "History is collected while the dashboard is open.",
      temperatureSeries: "Temperature",
      humiditySeries: "Humidity",
      chartCollecting: "Collecting readings…",
      chartAria: "Temperature and humidity chart for the last 10 minutes",
      chartLegendAria: "Chart legend"
    }
  };

  const languageSelect = document.getElementById("languageSelect");
  const themeSelect = document.getElementById("themeSelect");
  const status = document.getElementById("status");
  const statusText = document.getElementById("statusText");
  const temperature = document.getElementById("temp");
  const humidity = document.getElementById("hum");
  const updated = document.getElementById("updated");
  const chartCanvas = document.getElementById("historyChart");
  const chartEmpty = document.getElementById("chartEmpty");
  const chartContext = chartCanvas.getContext("2d");
  const systemTheme = window.matchMedia("(prefers-color-scheme: dark)");
  const HISTORY_WINDOW_MS = 10 * 60 * 1000;
  const HISTORY_STORAGE_KEY = "hy-sensor-history-v1";
  const HISTORY_MAX_SAMPLES = 310;
  const historySamples = [];

  function readPreference(key, fallback) {
    try {
      return localStorage.getItem(key) || fallback;
    } catch (_) {
      return fallback;
    }
  }

  function savePreference(key, value) {
    try {
      localStorage.setItem(key, value);
    } catch (_) {
      // Preferences still apply for this page load if storage is unavailable.
    }
  }

  function detectLanguage() {
    const deviceLanguage = (navigator.languages && navigator.languages[0]) || navigator.language || "en";
    return deviceLanguage.toLowerCase().startsWith("bg") ? "bg" : "en";
  }

  let languagePreference = readPreference("hy-language", "auto");
  let themePreference = readPreference("hy-theme", "auto");
  let currentLanguage = "en";

  function setLanguage(language) {
    currentLanguage = language === "bg" ? "bg" : "en";
    const messages = translations[currentLanguage];
    document.documentElement.lang = currentLanguage;
    document.querySelectorAll("[data-i18n]").forEach((element) => {
      const key = element.dataset.i18n;
      if (messages[key]) element.textContent = messages[key];
    });
    languageSelect.setAttribute("aria-label", messages.languageAria);
    themeSelect.setAttribute("aria-label", messages.themeAria);
    document.querySelector(".toolbar").setAttribute("aria-label", messages.settingsAria);
    document.querySelector(".readings").setAttribute("aria-label", messages.readingsAria);
    document.querySelector(".chart-legend").setAttribute("aria-label", messages.chartLegendAria);
    chartCanvas.setAttribute("aria-label", messages.chartAria);
    document.title = `HY-M302 | ${messages.title}`;
    drawHistoryChart();
  }

  function applyLanguage() {
    const language = languagePreference === "auto" ? detectLanguage() : languagePreference;
    languageSelect.value = languagePreference;
    setLanguage(language);
  }

  function applyTheme() {
    const theme = themePreference === "auto" ? (systemTheme.matches ? "dark" : "light") : themePreference;
    document.documentElement.dataset.theme = theme;
    themeSelect.value = themePreference;
    document.querySelector('meta[name="theme-color"]').content = theme === "dark" ? "#08131f" : "#f3f7fb";
    drawHistoryChart();
  }

  function setStatus(key, offline = false) {
    statusText.textContent = translations[currentLanguage][key];
    status.classList.toggle("offline", offline);
  }

  function saveHistory() {
    try {
      localStorage.setItem(HISTORY_STORAGE_KEY, JSON.stringify(historySamples));
    } catch (_) {
      // The graph remains available until this page closes if storage is full or disabled.
    }
  }

  function loadHistory() {
    let raw;
    try {
      raw = localStorage.getItem(HISTORY_STORAGE_KEY);
    } catch (_) {
      return;
    }
    if (!raw || raw.length > 40000) return;

    try {
      const savedSamples = JSON.parse(raw);
      if (!Array.isArray(savedSamples)) return;
      const now = Date.now();
      const cutoff = now - HISTORY_WINDOW_MS;
      const validSamples = savedSamples.filter((sample) =>
        sample && Number.isFinite(sample.timestamp) &&
        sample.timestamp >= cutoff && sample.timestamp <= now + 60000 &&
        Number.isFinite(sample.temp) && sample.temp >= -50 && sample.temp <= 100 &&
        Number.isFinite(sample.hum) && sample.hum >= 0 && sample.hum <= 100
      );
      validSamples.sort((first, second) => first.timestamp - second.timestamp);
      historySamples.push(...validSamples.slice(-HISTORY_MAX_SAMPLES));
      saveHistory();
    } catch (_) {
      // Ignore malformed browser storage and start a fresh chart.
    }
  }

  function recordReading(data, timestamp = Date.now()) {
    const temp = Number(data.temp);
    const hum = Number(data.hum);
    if (data.temp === null || data.hum === null || !Number.isFinite(temp) || !Number.isFinite(hum)) return;

    historySamples.push({ timestamp, temp, hum });
    trimHistory(timestamp);
    saveHistory();
  }

  function trimHistory(now) {
    const cutoff = now - HISTORY_WINDOW_MS;
    while (historySamples.length && historySamples[0].timestamp < cutoff) historySamples.shift();
    while (historySamples.length > HISTORY_MAX_SAMPLES) historySamples.shift();
  }

  function drawHistoryChart() {
    if (!chartContext) return;
    const bounds = chartCanvas.getBoundingClientRect();
    if (bounds.width <= 0) return;

    const pixelRatio = Math.max(1, window.devicePixelRatio || 1);
    const width = bounds.width;
    const height = bounds.height;
    const pixelWidth = Math.round(width * pixelRatio);
    const pixelHeight = Math.round(height * pixelRatio);
    if (chartCanvas.width !== pixelWidth || chartCanvas.height !== pixelHeight) {
      chartCanvas.width = pixelWidth;
      chartCanvas.height = pixelHeight;
    }
    chartContext.setTransform(pixelRatio, 0, 0, pixelRatio, 0, 0);
    chartContext.clearRect(0, 0, width, height);

    const now = Date.now();
    trimHistory(now);
    const visibleSamples = historySamples.filter((sample) => sample.timestamp >= now - HISTORY_WINDOW_MS);
    chartEmpty.hidden = visibleSamples.length >= 2;

    const styles = getComputedStyle(document.documentElement);
    const muted = styles.getPropertyValue("--muted").trim();
    const grid = styles.getPropertyValue("--chart-grid").trim();
    const tempColor = styles.getPropertyValue("--chart-temperature").trim();
    const humidityColor = styles.getPropertyValue("--chart-humidity").trim();
    const left = width < 360 ? 38 : 46;
    const right = width < 360 ? 36 : 43;
    const top = 12;
    const bottom = 32;
    const plotWidth = Math.max(1, width - left - right);
    const plotHeight = Math.max(1, height - top - bottom);

    chartContext.font = "11px system-ui, sans-serif";
    chartContext.fillStyle = muted;
    chartContext.strokeStyle = grid;
    chartContext.lineWidth = 1;
    chartContext.textBaseline = "middle";

    const tempValues = visibleSamples.map((sample) => sample.temp);
    const rawMin = tempValues.length ? Math.min(...tempValues) : 18;
    const rawMax = tempValues.length ? Math.max(...tempValues) : 28;
    const tempMin = Math.floor((rawMin - 1) * 2) / 2;
    let tempMax = Math.ceil((rawMax + 1) * 2) / 2;
    if (tempMax - tempMin < 2) tempMax = tempMin + 2;

    for (let tick = 0; tick <= 4; tick += 1) {
      const ratio = tick / 4;
      const y = top + ratio * plotHeight;
      const tempLabel = (tempMax - ratio * (tempMax - tempMin)).toFixed(1);
      const humidityLabel = String(100 - tick * 25);
      chartContext.beginPath();
      chartContext.moveTo(left, Math.round(y) + 0.5);
      chartContext.lineTo(left + plotWidth, Math.round(y) + 0.5);
      chartContext.stroke();
      chartContext.textAlign = "right";
      chartContext.fillText(tempLabel, left - 7, y);
      chartContext.textAlign = "left";
      chartContext.fillText(humidityLabel, left + plotWidth + 7, y);
    }

    const tickCount = Math.max(3, Math.min(6, Math.floor(plotWidth / 68) + 1));
    const timeFormat = new Intl.DateTimeFormat(currentLanguage, { hour: "2-digit", minute: "2-digit" });
    chartContext.textBaseline = "top";
    chartContext.textAlign = "center";
    for (let tick = 0; tick < tickCount; tick += 1) {
      const ratio = tick / (tickCount - 1);
      const timestamp = now - HISTORY_WINDOW_MS + ratio * HISTORY_WINDOW_MS;
      chartContext.fillText(timeFormat.format(new Date(timestamp)), left + ratio * plotWidth, top + plotHeight + 9);
    }

    function drawSeries(valueKey, color, minimum, maximum) {
      if (!visibleSamples.length) return;
      chartContext.strokeStyle = color;
      chartContext.fillStyle = color;
      chartContext.lineWidth = 2.5;
      chartContext.lineJoin = "round";
      chartContext.lineCap = "round";
      let segment = [];
      let lastTimestamp = null;

      function finishSegment() {
        if (segment.length === 1) {
          chartContext.beginPath();
          chartContext.arc(segment[0].x, segment[0].y, 3, 0, Math.PI * 2);
          chartContext.fill();
        } else if (segment.length > 1) {
          chartContext.beginPath();
          chartContext.moveTo(segment[0].x, segment[0].y);
          segment.slice(1).forEach((point) => chartContext.lineTo(point.x, point.y));
          chartContext.stroke();
        }
        segment = [];
      }

      visibleSamples.forEach((sample) => {
        const point = {
          x: left + ((sample.timestamp - (now - HISTORY_WINDOW_MS)) / HISTORY_WINDOW_MS) * plotWidth,
          y: top + (1 - (sample[valueKey] - minimum) / (maximum - minimum)) * plotHeight
        };
        if (segment.length && sample.timestamp - lastTimestamp > 6000) {
          finishSegment();
        }
        segment.push(point);
        lastTimestamp = sample.timestamp;
      });
      finishSegment();
    }

    drawSeries("temp", tempColor, tempMin, tempMax);
    drawSeries("hum", humidityColor, 0, 100);
  }

  async function refreshReadings() {
    try {
      const response = await fetch("/api/sensors", { cache: "no-store" });
      if (!response.ok) throw new Error("Sensor endpoint unavailable");
      const data = await response.json();
      const temp = data.temp === null ? NaN : Number(data.temp);
      const hum = data.hum === null ? NaN : Number(data.hum);
      const sensorFailed = !Number.isFinite(temp) || !Number.isFinite(hum);
      temperature.textContent = Number.isFinite(temp) ? temp.toFixed(1) : "--";
      humidity.textContent = Number.isFinite(hum) ? hum.toFixed(1) : "--";
      updated.textContent = new Intl.DateTimeFormat(currentLanguage, { timeStyle: "medium" }).format(new Date());
      setStatus(sensorFailed ? "statusCheckSensor" : "statusOnline", sensorFailed);
      if (!sensorFailed) recordReading(data);
      drawHistoryChart();
    } catch (_) {
      setStatus("statusNoConnection", true);
      drawHistoryChart();
    }
  }

  languageSelect.addEventListener("change", () => {
    languagePreference = languageSelect.value;
    savePreference("hy-language", languagePreference);
    applyLanguage();
    refreshReadings();
  });

  themeSelect.addEventListener("change", () => {
    themePreference = themeSelect.value;
    savePreference("hy-theme", themePreference);
    applyTheme();
  });

  systemTheme.addEventListener("change", () => {
    if (themePreference === "auto") applyTheme();
  });

  window.addEventListener("languagechange", () => {
    if (languagePreference === "auto") {
      applyLanguage();
      refreshReadings();
    }
  });

  document.getElementById("refreshButton").addEventListener("click", refreshReadings);
  window.addEventListener("resize", drawHistoryChart);
  loadHistory();
  applyLanguage();
  applyTheme();
  refreshReadings();
  window.setInterval(refreshReadings, 2000);
})();
