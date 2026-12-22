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
      temperatureHint: "DHT11 · обновяване през 2 секунди",
      humidityLabel: "Относителна влажност",
      humidityHint: "DHT11 · сензор на D4",
      lastUpdatedLabel: "Последно обновяване",
      waiting: "Изчакване",
      networkHint: "Отвори адреса на платката от устройство в същата Wi-Fi мрежа.",
      refresh: "Обнови сега",
      languageAria: "Език на интерфейса",
      themeAria: "Цветова тема",
      readingsAria: "Показания на сензорите"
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
      temperatureHint: "DHT11 · refreshes every 2 seconds",
      humidityLabel: "Relative humidity",
      humidityHint: "DHT11 · sensor on D4",
      lastUpdatedLabel: "Last updated",
      waiting: "Waiting",
      networkHint: "Open the board address from a device on the same Wi-Fi network.",
      refresh: "Refresh now",
      languageAria: "Interface language",
      themeAria: "Color theme",
      readingsAria: "Sensor readings"
    }
  };

  const languageSelect = document.getElementById("languageSelect");
  const themeSelect = document.getElementById("themeSelect");
  const status = document.getElementById("status");
  const statusText = document.getElementById("statusText");
  const temperature = document.getElementById("temp");
  const humidity = document.getElementById("hum");
  const updated = document.getElementById("updated");
  const systemTheme = window.matchMedia("(prefers-color-scheme: dark)");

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
    document.title = `HY-M302 | ${messages.title}`;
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
  }

  function setStatus(key, offline = false) {
    statusText.textContent = translations[currentLanguage][key];
    status.classList.toggle("offline", offline);
  }

  async function refreshReadings() {
    try {
      const response = await fetch("/api/sensors", { cache: "no-store" });
      if (!response.ok) throw new Error("Sensor endpoint unavailable");
      const data = await response.json();
      const sensorFailed = data.temp === null || data.hum === null;
      temperature.textContent = data.temp === null ? "--" : Number(data.temp).toFixed(1);
      humidity.textContent = data.hum === null ? "--" : Number(data.hum).toFixed(1);
      updated.textContent = new Intl.DateTimeFormat(currentLanguage, { timeStyle: "medium" }).format(new Date());
      setStatus(sensorFailed ? "statusCheckSensor" : "statusOnline", sensorFailed);
    } catch (_) {
      setStatus("statusNoConnection", true);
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
  applyLanguage();
  applyTheme();
  refreshReadings();
  window.setInterval(refreshReadings, 2000);
})();
