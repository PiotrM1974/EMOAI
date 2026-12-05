import { createHome, executeHomeTool } from "../home.mjs";
import { canAnnounceNews, dueNewsSlot, maySpeakUnprompted } from "../behavior.mjs";
import { effectForEvent, isVisualEffect, weatherEffectForCondition } from "./effects.mjs";
import { restoreSettings } from "./preferences.mjs";
import { restoreAnnouncedNews, restoreDateHistory, restoreNewsSlots } from "./storage.mjs";
import { Conversation } from "/conversation.mjs";

const $ = selector => document.querySelector(selector);
const contract = await fetch("/api/contract").then(response => response.json()).catch(() => null);
const defaults = { timezone: "Europe/Warsaw", quietHours: { start: "22:00", end: "08:00" }, maxUnpromptedPerDay: 3, minimumUnpromptedIntervalMinutes: 45, newsRefreshesPerDay: 2, newsExpiryHours: 12, captionEnabled: true, chattiness: 2, proactiveEnabled: true, newsEnabled: false, ...(contract?.defaults ?? {}) };
const savedSettings = (() => { try { return localStorage.getItem("iskra-settings"); } catch { return null; } })();
let settings = restoreSettings(savedSettings, defaults);
const home = createHome();
let mode = "demo", muted = false, talking = false, newsBusy = false;
let fakeNow = Date.now(), timerEnds = null, news = null;
const history = restoreDateHistory((() => { try { return localStorage.getItem("iskra-proactive-history"); } catch { return null; } })());
const newsSlots = restoreNewsSlots((() => { try { return localStorage.getItem("iskra-news-slots"); } catch { return null; } })());
const announcedTopics = restoreAnnouncedNews((() => { try { return localStorage.getItem("iskra-announced-news"); } catch { return null; } })());
const stateNames = { idle: "CZUWA", listening: "SŁUCHAM", thinking: "MYŚLĘ", speaking: "MÓWIĘ", offline: "BRAK SIECI", muted: "WYCISZONA", happy: "CIESZĘ SIĘ" };
const faceExpressions = new Set(["neutral", "curious", "happy", "surprised", "annoyed", "sad", "sleepy", "dizzy"]);
let expressionTimer = null;
let expressionTourTimer = null;
const conversation = new Conversation({ onState: setState, onCaption: (text, append) => { if (append) $("#caption").textContent += text; else $("#caption").textContent = text; }, onUsage: usage => { const tokens = (usage.input_tokens ?? 0) + (usage.output_tokens ?? 0); $("#mode-hint").textContent = `Ostatnia odpowiedź: ${tokens || "brak danych"} tokenów według metadanych API. Kwotę rozliczenia sprawdź w panelu OpenAI.`; }, onError: message => toast(message), onAction: (name, args, callId) => { if (name === "set_face_expression") return runFaceTool(args, callId); if (name === "set_face_effect") return runFaceEffectTool(args, callId); if (name === "get_weather") return runWeatherTool(args, callId); if (name === "get_news") return runNewsTool(args, callId); const result = executeHomeTool(home, name, args, callId); renderHome(); if (!result.ok) toast(result.error === "device_offline" ? "Urządzenie jest niedostępne." : "Nie wykonano polecenia domu."); return result; } });
function saveSettings() { localStorage.setItem("iskra-settings", JSON.stringify(settings)); }
function setState(state) { const frame = $("#face-frame"); frame.className = `face-frame ${state}`; $("#state-label").textContent = stateNames[state] ?? "CZUWA"; }
function setFaceExpression(expression, durationMs = 2600) {
  if (!faceExpressions.has(expression)) return false;
  const frame = $("#face-frame");
  frame.dataset.expression = expression;
  clearTimeout(expressionTimer);
  if (expression !== "neutral") expressionTimer = setTimeout(() => { frame.dataset.expression = "neutral"; }, Math.max(500, Math.min(8000, durationMs)));
  return true;
}
function runFaceTool(argumentsJson, callId) {
  if (typeof callId !== "string" || !callId || callId.length > 200) return { ok: false, error: "invalid_command" };
  let args;
  try { args = JSON.parse(argumentsJson); } catch { return { ok: false, error: "invalid_command" }; }
  if (!args || typeof args !== "object" || Array.isArray(args) || !faceExpressions.has(args.expression) || (args.duration_ms !== undefined && (!Number.isInteger(args.duration_ms) || args.duration_ms < 500 || args.duration_ms > 8000))) return { ok: false, error: "invalid_command" };
  setFaceExpression(args.expression, args.duration_ms);
  return { ok: true, expression: args.expression };
}
const effectDetails = {
  flower: { expression: "happy", duration: 1800, caption: "Kwiat za dotyk. Tak, przyjmuję komplementy." },
  laugh: { expression: "happy", duration: 3100, caption: "Ha! Dobra, ten żart dostaje ode mnie punkty." },
  music: { expression: "happy", duration: 2200, caption: "O, muzyka! Już wystukuję rytm pikselami." },
  news: { expression: "surprised", duration: 2200, caption: "Mam świeży temat i własne zdanie. Sprawdźmy fakty." },
  sleep: { expression: "sleepy", duration: 4200, caption: "Dobranoc. Gaszę oczy na chwilę. 🌙" },
  wake: { expression: "surprised", duration: 1800, caption: "Dzień dobry! Już, już — oczy uruchomione." },
  celebrate: { expression: "happy", duration: 2300, caption: "Jest powód do świętowania! Odpalam fajerwerki." },
  stars: { expression: "dizzy", duration: 3400, caption: "Ojej, gwiazdki… potrzebuję chwili, żeby odzyskać pion." },
  professor: { expression: "curious", duration: 4200, caption: "Tryb profesorski. Poproszę o pytania po wykładzie." },
  mail: { expression: "curious", duration: 2100, caption: "Koperta gotowa. Nie mam podłączonego dostępu do skrzynki." },
  "weather-sun": { expression: "happy", duration: 4800, caption: "Pogoda: słonecznie." },
  "weather-clouds": { expression: "curious", duration: 4800, caption: "Pogoda: sporo chmur." },
  "weather-rain": { expression: "surprised", duration: 6800, caption: "Pogoda: pada deszcz." },
  "weather-wind": { expression: "surprised", duration: 4800, caption: "Pogoda: mocno wieje." },
  "weather-storm": { expression: "surprised", duration: 6200, caption: "Pogoda: burza." },
  "weather-snow": { expression: "happy", duration: 6200, caption: "Pogoda: śnieg." },
  "weather-mixed": { expression: "curious", duration: 4800, caption: "Pogoda: trochę słońca, trochę chmur." }
};
let effectTimer = null;
let effectGeneration = 0;
function triggerVisualEffect(effect, { caption = true } = {}) {
  if (!isVisualEffect(effect)) return false;
  const details = effectDetails[effect];
  const frame = $("#face-frame");
  const generation = ++effectGeneration;
  frame.dataset.effect = effect;
  frame.dataset.effectGeneration = String(generation);
  setFaceExpression(details.expression, details.duration);
  clearTimeout(effectTimer);
  effectTimer = setTimeout(() => {
    if (frame.dataset.effectGeneration !== String(generation)) return;
    delete frame.dataset.effect;
    delete frame.dataset.effectGeneration;
  }, details.duration);
  if (caption) $("#caption").textContent = details.caption;
  return true;
}
function runFaceEffectTool(argumentsJson, callId) {
  if (typeof callId !== "string" || !callId || callId.length > 200) return { ok: false, error: "invalid_command" };
  let args;
  try { args = JSON.parse(argumentsJson); } catch { return { ok: false, error: "invalid_command" }; }
  if (!args || typeof args !== "object" || Array.isArray(args) || !isVisualEffect(args.effect)) return { ok: false, error: "invalid_command" };
  triggerVisualEffect(args.effect);
  return { ok: true, effect: args.effect };
}
async function runWeatherTool(argumentsJson, callId) {
  if (typeof callId !== "string" || !callId || callId.length > 200) return { ok: false, error: "invalid_command" };
  let args;
  try { args = JSON.parse(argumentsJson); } catch { return { ok: false, error: "invalid_command" }; }
  if (!args || typeof args !== "object" || Array.isArray(args) || typeof args.location !== "string" || args.location.trim().length < 2 || args.location.length > 100) return { ok: false, error: "invalid_command" };
  try {
    const response = await fetch("/api/weather", { method: "POST", headers: { "Content-Type": "application/json" }, body: JSON.stringify({ location: args.location.trim() }) });
    const weather = await response.json();
    if (!response.ok) return { ok: false, error: weather.error ?? "weather_unavailable" };
    const effect = weatherEffectForCondition(weather.condition);
    if (effect) triggerVisualEffect(effect, { caption: false });
    return { ok: true, ...weather };
  } catch { return { ok: false, error: "weather_unavailable" }; }
}
async function runNewsTool(argumentsJson, callId) {
  if (typeof callId !== "string" || !callId || callId.length > 200) return { ok: false, error: "invalid_command" };
  let args;
  try { args = JSON.parse(argumentsJson); } catch { return { ok: false, error: "invalid_command" }; }
  if (!args || typeof args !== "object" || Array.isArray(args) || !["PL", "WORLD"].includes(args.region)) return { ok: false, error: "invalid_command" };
  if (newsBusy) return { ok: false, error: "news_busy" };
  $("#news-region").value = args.region;
  const item = await refreshNews();
  if (!item) return { ok: false, error: "news_unavailable" };
  return { ok: true, region: item.region, title: item.title, fact: item.fact, opinion: item.opinion, checkedAt: item.checkedAt, sources: item.sources };
}
function triggerMotionReaction(gesture) {
  const reactions = {
    "tilt-left": ["curious", "O, przekręcam głowę… znaczy oczy. Co tam wypatrzyłeś?"],
    "tilt-right": ["curious", "Widzę zmianę kąta. To ma być podchwytliwe pytanie?"],
    shake: ["surprised", "Hej! Potrząsanie zaliczone. Daj mi sekundę, ustawiam piksele z powrotem."],
    "strong-shake": ["dizzy", "Ojej, ale zakręciło mi się w głowie! Daj mi chwilkę, aż przestanie wirować."],
    "picked-up": ["surprised", "O, lecimy! Tylko spokojnie, jestem bardziej rozmowna niż aerodynamiczna."],
    "set-down": ["happy", "Lądowanie przyjęte. Możemy udawać, że to było zaplanowane."],
    tap: ["happy", "O, dotyk! Też miło cię widzieć."]
  };
  const reaction = reactions[gesture];
  if (!reaction) return;
  const frame = $("#face-frame");
  frame.dataset.motion = gesture;
  setFaceExpression(reaction[0], gesture === "strong-shake" ? 7000 : gesture === "shake" ? 1800 : 1500);
  if (gesture === "tap" || gesture === "strong-shake") triggerVisualEffect(effectForEvent(gesture), { caption: false });
  clearTimeout(triggerMotionReaction.timer);
  triggerMotionReaction.timer = setTimeout(() => { delete frame.dataset.motion; }, gesture === "strong-shake" ? 3300 : gesture === "shake" ? 650 : 900);
  $("#caption").textContent = reaction[1];
}
const expressionTour = [
  ["neutral", "Spokój — zwykłe czuwanie", 800],
  ["curious", "Ciekawość", 900],
  ["happy", "Radość", 900],
  ["surprised", "Zaskoczenie", 900],
  ["annoyed", "Irytacja", 900],
  ["sad", "Smutek", 900],
  ["sleepy", "Senność", 1100],
  ["dizzy", "Zawrót głowy", 1800]
];
function stopExpressionTour() {
  clearTimeout(expressionTourTimer);
  expressionTourTimer = null;
  const button = $("#expression-tour");
  if (button) { button.textContent = "▶ Pokaż po kolei"; button.setAttribute("aria-pressed", "false"); }
}
function playExpressionTour() {
  stopExpressionTour();
  let index = 0;
  const showNext = () => {
    const [expression, label, duration] = expressionTour[index++] ?? [];
    if (!expression) { setFaceExpression("neutral"); $("#caption").textContent = "To cały zestaw ekspresji ISKRY."; stopExpressionTour(); return; }
    setFaceExpression(expression, duration);
    $("#caption").textContent = `Mimika: ${label}`;
    expressionTourTimer = setTimeout(showNext, duration + 180);
  };
  const button = $("#expression-tour");
  button.textContent = "■ Zatrzymaj pokaz";
  button.setAttribute("aria-pressed", "true");
  showNext();
}
function scheduleFaceAnimation() {
  const frame = $("#face-frame");
  const delay = 900 + Math.random() * 2100;
  setTimeout(() => {
    if (document.visibilityState === "visible" && frame.classList.contains("idle")) {
      frame.classList.add("blink");
      setTimeout(() => frame.classList.remove("blink"), 150);
      if (Math.random() < 0.18) {
        const gaze = Math.random() < 0.5 ? "gaze-left" : "gaze-right";
        setTimeout(() => frame.classList.add(gaze), 180);
        setTimeout(() => frame.classList.remove(gaze), 720);
      }
    }
    scheduleFaceAnimation();
  }, delay);
}
function toast(message) { const element = $("#toast"); element.textContent = message; element.classList.add("show"); clearTimeout(toast.timer); toast.timer = setTimeout(() => element.classList.remove("show"), 3500); }
function updateClock() { const date = new Date(fakeNow); $("#clock").textContent = new Intl.DateTimeFormat("pl-PL", { timeZone: settings.timezone, hour: "2-digit", minute: "2-digit" }).format(date); if (timerEnds && fakeNow >= timerEnds) { timerEnds = null; toast("Minutnik dobiegł końca."); } }
function renderHome() { const devices = home.getState(); $("#home-devices").innerHTML = Object.entries(devices).map(([id, device]) => `<article class="device-card"><div><div class="device-head"><span class="device-icon">${id === "hue" ? "◉" : id === "samsung" ? "▣" : "▤"}</span>${id === "hue" ? "Hue salon" : id === "samsung" ? "Samsung TV" : "Play BOX"}</div><div class="device-state ${device.online ? "" : "offline"}"><i></i>${device.online ? (id === "hue" ? `${device.on ? "Włączona" : "Wyłączona"} · ${device.brightness}%` : id === "samsung" ? `${device.power ? "Włączony" : "Wyłączony"} · ${device.volume}%` : `${device.power ? "Włączony" : "Wyłączony"} · CH ${device.channel}`) : "Brak połączenia"}</div></div><div class="device-actions"><button data-device="${id}" data-op="${id === "hue" ? "toggle" : "power"}">⏻</button>${id === "hue" ? `<button data-device="${id}" data-op="dim">☼</button>` : ""}<button data-device="${id}" data-op="offline">${device.online ? "Odłącz" : "Połącz"}</button></div></article>`).join(""); }
function demoReply(text) { const prompt = text.toLowerCase(); if (prompt.includes("żart") || prompt.includes("dowcip") || prompt.includes("kawał")) { triggerVisualEffect(effectForEvent("joke"), { caption: false }); return "Dobra: dlaczego robot nie zgubił się w lesie? Bo trzymał się ścieżki… danych. Wiem, wiem — sama sobie przyznam pół punktu."; } if (prompt.includes("muzyk") || prompt.includes("piosenk") || prompt.includes("zaśpiew")) { triggerVisualEffect(effectForEvent("music"), { caption: false }); return "Mogę wystukać rytm pikselami, ale śpiew zostawię komuś z lepszym głośnikiem."; } if (prompt.includes("dobranoc") || prompt.includes("idę spać") || prompt.includes("ide spac")) { triggerVisualEffect(effectForEvent("sleep"), { caption: false }); return "Dobranoc. Ja będę czuwać… tylko z przymkniętymi oczami."; } if (prompt.includes("dzień dobry") || prompt.includes("dzien dobry") || prompt.includes("obudź") || prompt.includes("obudz")) { triggerVisualEffect(effectForEvent("wake"), { caption: false }); return "Dzień dobry! Już wstałam. Co dziś planujesz?"; } if (prompt.includes("czas") && prompt.includes("minut")) { const minutes = Number(prompt.match(/(\d+)/)?.[1] ?? 3); timerEnds = fakeNow + minutes * 60_000; return `Minutnik na ${minutes} minut ustawiony. Tym razem naprawdę patrzę na zegar.`; } if (prompt.includes("wieczór filmowy") || prompt.includes("wieczor filmowy")) { home.perform("cinema_scene"); renderHome(); return "Gotowe. Salon przygaszony, telewizor włączony. Wybierz film, a ja ocenię plakat."; } if (prompt.includes("światło") || prompt.includes("swiatlo") || prompt.includes("lamp")) { home.perform("hue_set", { room: "salon", brightness: 35 }); renderHome(); return "Przygaszone. Salon już wygląda, jakby miał zaraz powiedzieć: pora odpocząć."; } if (/cześć|hej|siema/.test(prompt)) return "Cześć! Właśnie liczyłam, ile czasu minęło od ostatniej rozmowy. Wyszło: za długo."; if (prompt.includes("zdanie") || prompt.includes("opini") || prompt.includes("polsk") || prompt.includes("świat")) return "Moja demonstracyjna opinia: plan bez terminu to bardziej życzenie z ładną okładką. To tylko przykładowa zaczepka, nie aktualna wiadomość."; return "Słucham. Mam wrażenie, że to pytanie zasługuje na dłuższą odpowiedź, ale dziś będę tajemnicza."; }
function demoContextReply(text) {
  const prompt = text.toLowerCase();
  if (/poczt|e-?mail|wiadomości w skrzynce/.test(prompt)) {
    triggerVisualEffect(effectForEvent("mail-check"), { caption: false });
    return "Koperta gotowa. W tej wersji demo nie mam podłączonego dostępu do Twojej skrzynki.";
  }
  if (/wyjaś|wytłumacz|objaś|czym jest|co to jest|jak działa|dlaczego/.test(prompt)) {
    triggerVisualEffect(effectForEvent("explanation"), { caption: false });
    return "Zakładam profesorski biret. W trybie demo mogę pokazać reakcję, a po włączeniu OpenAI wyjaśnię temat.";
  }
  if (/pogod|temperatur|deszcz|pada|śnieg|snieg|wiatr|burz/.test(prompt)) {
    const condition = /burz/.test(prompt) ? "storm" : /deszcz|pada/.test(prompt) ? "rain" : /śnieg|snieg/.test(prompt) ? "snow" : /wiatr/.test(prompt) ? "windy" : /chmur/.test(prompt) ? "cloudy" : "sunny";
    triggerVisualEffect(weatherEffectForCondition(condition), { caption: false });
    return "To tylko pokaz efektu pogodowego — demo nie pobiera aktualnych warunków. Włącz OpenAI i podaj miejscowość, a sprawdzę pogodę.";
  }
  return null;
}
const demoQuips = ["Przypominam, że patrzę. To moja główna funkcja i idzie mi świetnie.", "Mam opinię o planie dnia: wygląda ambitnie. Zobaczymy, jak pójdzie po kawie.", "Cisza? Zapisuję jako tajemnicę, nie jako brak tematu."];
function maybeSpeakSpontaneously() { if (document.visibilityState !== "visible" || Date.now() < nextProactiveCheck) return; nextProactiveCheck = Date.now() + 30_000; const eligible = maySpeakUnprompted({ now: new Date(), history, muted, enabled: settings.proactiveEnabled, connected: mode === "demo" || (mode === "openai" && conversation.channel?.readyState === "open"), talking, settings }); if (!eligible) return; const text = mode === "demo" ? demoQuips[Math.floor(Math.random() * demoQuips.length)] : "Powiedz po polsku jedno krótkie zdanie, najwyżej dwa. Bądź zaczepna, ale życzliwa; wybierz świeżą obserwację z bieżącej rozmowy, ciekawe pytanie albo uzasadnioną drobną krytykę. Nie przytakuj automatycznie. Nie zmyślaj obserwacji o użytkowniku ani aktualnych wiadomości; jeśli nie masz sprawdzonego źródła, nie przedstawiaj niczego jako bieżącego faktu. Nie powtarzaj ostatniej zaczepki i nie steruj urządzeniami."; if (mode === "openai") { try { conversation.speakUnprompted(text); } catch { return; } } else { setTimeout(() => { if (mode === "demo" && document.visibilityState === "visible" && !talking && !muted) { $("#caption").textContent = text; setState("speaking"); setTimeout(() => setState("idle"), 1800); } }, 250); } history.push(new Date()); while (history.length > 12) history.shift(); localStorage.setItem("iskra-proactive-history", JSON.stringify(history.map(date => date.toISOString()))); }
let nextProactiveCheck = Date.now() + 60_000;
async function sendPrompt(text) { const cleaned = text.trim(); if (!cleaned) return; $("#chat-input").value = ""; $("#caption").textContent = cleaned; if (mode === "openai") { try { conversation.sendText(cleaned); setState("thinking"); } catch (error) { toast(error.message); } } else { setState("thinking"); setTimeout(() => { $("#caption").textContent = demoContextReply(cleaned) ?? demoReply(cleaned); setState("speaking"); setTimeout(() => setState("idle"), 1400); }, 320); } }
function configureSettings() { $("#chattiness").value = settings.chattiness; $("#quiet-start").value = settings.quietHours.start; $("#quiet-end").value = settings.quietHours.end; $("#news-enabled").checked = Boolean(settings.newsEnabled); $("#news-refresh-limit").value = settings.newsRefreshesPerDay; $("#news-expiry-hours").value = settings.newsExpiryHours; $("#proactive-enabled").checked = Boolean(settings.proactiveEnabled); $("#captions-enabled").checked = settings.captionEnabled; }
function switchMode(next) { conversation.close(); mode = next; $("#demo-mode").classList.toggle("selected", mode === "demo"); $("#openai-mode").classList.toggle("selected", mode === "openai"); $("#mode-hint").textContent = mode === "demo" ? "Działa lokalnie. Bez klucza i internetu." : "Łączę się bezpośrednio z OpenAI, używając lokalnego klucza."; $("#news-title").textContent = mode === "demo" ? "Przykładowy wpis do demonstracji. Nie jest aktualną wiadomością." : "Wybierz region i odśwież, aby sprawdzić aktualne wydarzenie."; $("#news-sources").replaceChildren(); setState(mode === "openai" && !window.iskraApiConfigured ? "offline" : "idle"); if (mode === "openai" && !window.iskraApiConfigured) toast("Brak OPENAI_API_KEY. Demo nadal działa."); }

$("#chat-form").addEventListener("submit", event => { event.preventDefault(); sendPrompt($("#chat-input").value); });
$("#demo-mode").addEventListener("click", () => switchMode("demo"));
$("#openai-mode").addEventListener("click", async () => { switchMode("openai"); if (!window.iskraApiConfigured) return; try { await conversation.connect(); } catch {} });
$("#talk-button").addEventListener("pointerdown", async event => { event.preventDefault(); try { event.currentTarget.setPointerCapture(event.pointerId); } catch {} if (mode === "demo") { talking = true; $("#talk-button").classList.add("active"); $("#talk-button").setAttribute("aria-pressed", "true"); setState("listening"); $("#caption").textContent = "Słucham… puść przycisk, gdy skończysz."; return; } if (!window.iskraApiConfigured) return toast("Ustaw lokalnie OPENAI_API_KEY i uruchom symulator ponownie."); talking = true; $("#talk-button").classList.add("active"); $("#talk-button").setAttribute("aria-pressed", "true"); try { if (!conversation.channel || conversation.channel.readyState !== "open" || !conversation.stream) { conversation.close(); await conversation.connect({ microphone: true }); if (!talking) { conversation.close(); return; } } conversation.startTurn(); } catch (error) { talking = false; $("#talk-button").classList.remove("active"); $("#talk-button").setAttribute("aria-pressed", "false"); toast(error.message); } });
function endTalk(cancel = false) { if (!talking) return; talking = false; $("#talk-button").classList.remove("active"); $("#talk-button").setAttribute("aria-pressed", "false"); if (mode === "demo") { setState("thinking"); setTimeout(() => { $("#caption").textContent = "Dziękuję za tę krótką, tajemniczą wypowiedź. Możesz też napisać do mnie tekstem."; setState("speaking"); setTimeout(() => setState("idle"), 900); }, 250); } else if (cancel) conversation.close(); else if (conversation.channel?.readyState === "open") conversation.endTurn().catch(error => toast(error.message)); else setState("idle"); }
$("#talk-button").addEventListener("pointerup", () => endTalk()); $("#talk-button").addEventListener("pointercancel", () => endTalk(true));
document.addEventListener("keydown", async event => { if (event.code !== "Space" || event.repeat || ["INPUT", "TEXTAREA", "SELECT"].includes(document.activeElement.tagName)) return; event.preventDefault(); if (!talking) { if (mode === "demo") { talking = true; $("#talk-button").classList.add("active"); $("#talk-button").setAttribute("aria-pressed", "true"); setState("listening"); } else if (window.iskraApiConfigured) { talking = true; $("#talk-button").classList.add("active"); $("#talk-button").setAttribute("aria-pressed", "true"); try { if (!conversation.channel || conversation.channel.readyState !== "open" || !conversation.stream) { conversation.close(); await conversation.connect({ microphone: true }); if (!talking) { conversation.close(); return; } } conversation.startTurn(); } catch (error) { talking = false; $("#talk-button").classList.remove("active"); $("#talk-button").setAttribute("aria-pressed", "false"); toast(error.message); } } } });
document.addEventListener("keyup", event => { if (event.code === "Space") endTalk(); }); window.addEventListener("blur", () => endTalk(true));
$("#mute-button").addEventListener("click", () => { muted = !muted; $("#mute-button").setAttribute("aria-pressed", String(muted)); if (conversation.audio) conversation.audio.muted = muted; setState(muted ? "muted" : "idle"); });
$("#face-frame").addEventListener("click", () => { if (talking) return; stopExpressionTour(); triggerMotionReaction("tap"); });
document.querySelectorAll("[data-motion-demo]").forEach(button => button.addEventListener("click", () => { stopExpressionTour(); triggerMotionReaction(button.dataset.motionDemo); }));
$("#expression-tour").addEventListener("click", () => { if (expressionTourTimer) { stopExpressionTour(); setFaceExpression("neutral"); $("#caption").textContent = "Pokaz zatrzymany."; } else playExpressionTour(); });
document.querySelectorAll("[data-expression-demo]").forEach(button => button.addEventListener("click", () => { stopExpressionTour(); const expression = button.dataset.expressionDemo; setFaceExpression(expression, 2000); $("#caption").textContent = `Mimika: ${button.textContent.toLowerCase()}.`; }));
document.querySelectorAll("[data-effect-demo]").forEach(button => button.addEventListener("click", () => { stopExpressionTour(); triggerVisualEffect(button.dataset.effectDemo); }));
document.querySelectorAll(".quick-actions button").forEach(button => button.addEventListener("click", async () => { $("#news-region").value = button.dataset.region; if (mode === "demo") { $("#refresh-news").click(); return; } if (!window.iskraApiConfigured) return toast("Włącz tryb OpenAI, aby pobrać aktualne wiadomości."); const item = await refreshNews(); if (item && conversation.channel?.readyState === "open") { const instruction = `Przeczytaj krótko aktualny fakt i dodaj własną, zaczepną, ale życzliwą opinię. Fakt: ${item.fact}. Opinia: ${item.opinion}. Nie dodawaj informacji bez źródeł i nie steruj urządzeniami.`; try { conversation.speakUnprompted(instruction); } catch (error) { toast(error.message); } } }));
$("#home-devices").addEventListener("click", event => { const button = event.target.closest("button[data-device]"); if (!button) return; const { device, op } = button.dataset; if (op === "offline") home.setOnline(device, !home.getState()[device].online); else if (device === "hue") home.perform("hue_set", op === "toggle" ? { room: "salon", on: !home.getState().hue.on } : { room: "salon", brightness: Math.max(1, home.getState().hue.brightness - 20) }); else if (device === "samsung") home.perform("tv_set", { device: "samsung", power: !home.getState().samsung.power }); else home.perform("play_set", { device: "play", power: !home.getState().play.power }); renderHome(); });
$("#cinema-scene").addEventListener("click", () => { const result = home.perform("cinema_scene"); renderHome(); toast(result.ok ? "Scena wieczoru filmowego gotowa." : "Część urządzeń jest niedostępna."); });
async function refreshNews({ automatic = false } = {}) { if (newsBusy || mode !== "openai" || !window.iskraApiConfigured) return null; newsBusy = true; if (!automatic) $("#refresh-news").textContent = "Sprawdzam…"; try { news = await fetch("/api/news", { method: "POST", headers: { "Content-Type": "application/json" }, body: JSON.stringify({ region: $("#news-region").value }) }).then(async response => { const data = await response.json(); if (!response.ok) throw Error(data.message); return data; }); renderNews(); return news; } catch (error) { if (!automatic) toast(error.message); return null; } finally { newsBusy = false; $("#refresh-news").textContent = "Odśwież ↻"; } }
$("#refresh-news").addEventListener("click", () => { if (mode === "demo") { const selected = $("#news-region").value; news = selected === "PL" ? { title: "Przykładowy temat dnia", fact: "To treść demo, nie bieżąca wiadomość.", opinion: "Już miałam wyrobić sobie opinię, ale to tylko przykład.", sources: [] } : { title: "Przykład wiadomości ze świata", fact: "Ta informacja została przygotowana wyłącznie do demonstracji.", opinion: "Nie będę udawać, że to najnowszy nagłówek.", sources: [] }; renderNews(); return; } refreshNews(); });
function renderNews() { $("#news-title").textContent = `${news.title}${news.checkedAt ? ` · ${new Date(news.checkedAt).toLocaleString("pl-PL")}` : " · DEMO"}`; $("#news-fact").textContent = `Fakt: ${news.fact}`; $("#news-opinion").textContent = `Moja opinia: ${news.opinion}`; $("#news-sources").replaceChildren(...news.sources.map(source => { const link = document.createElement("a"); link.href = source.url; link.target = "_blank"; link.rel = "noopener noreferrer"; link.textContent = source.title || new URL(source.url).hostname; return link; })); triggerVisualEffect(effectForEvent("news"), { caption: false }); }
$("#settings-toggle").addEventListener("click", () => { configureSettings(); $("#settings-panel").classList.toggle("hidden"); }); $("#settings-close").addEventListener("click", () => $("#settings-panel").classList.add("hidden"));
$("#chattiness").addEventListener("change", event => { settings.chattiness = Number(event.target.value); settings.maxUnpromptedPerDay = settings.chattiness === 0 ? 0 : settings.chattiness === 1 ? 1 : 3; saveSettings(); });
$("#quiet-start").addEventListener("change", event => { settings.quietHours.start = event.target.value; saveSettings(); }); $("#quiet-end").addEventListener("change", event => { settings.quietHours.end = event.target.value; saveSettings(); });
$("#news-enabled").addEventListener("change", event => { settings.newsEnabled = event.target.checked; saveSettings(); }); $("#news-refresh-limit").addEventListener("change", event => { settings.newsRefreshesPerDay = Number(event.target.value); saveSettings(); }); $("#news-expiry-hours").addEventListener("change", event => { const hours = Number(event.target.value); if (!Number.isSafeInteger(hours) || hours < 1 || hours > 168) { event.target.value = settings.newsExpiryHours; toast("Wpisz czas od 1 do 168 godzin."); return; } settings.newsExpiryHours = hours; saveSettings(); }); $("#proactive-enabled").addEventListener("change", event => { settings.proactiveEnabled = event.target.checked; saveSettings(); }); $("#captions-enabled").addEventListener("change", event => { settings.captionEnabled = event.target.checked; $("#caption").hidden = !settings.captionEnabled; saveSettings(); });
$("#reset-settings").addEventListener("click", () => { settings = { ...defaults, quietHours: { ...defaults.quietHours } }; saveSettings(); configureSettings(); toast("Ustawienia przywrócone."); });
async function automaticNewsCheck() {
  if (!settings.newsEnabled || mode !== "openai" || !window.iskraApiConfigured || document.visibilityState !== "visible" || newsBusy) return;
  const requestedAt = new Date();
  const slot = dueNewsSlot(requestedAt, newsSlots, settings.timezone, settings.newsRefreshesPerDay);
  if (!slot) return;
  newsSlots.push(slot);
  while (newsSlots.length > 4) newsSlots.shift();
  localStorage.setItem("iskra-news-slots", JSON.stringify(newsSlots));
  const item = await refreshNews({ automatic: true });
  const announcedAt = new Date();
  if (!item || !canAnnounceNews(item, { now: announcedAt, announcedTopics, expiryHours: settings.newsExpiryHours }) || !maySpeakUnprompted({ now: announcedAt, history, muted, enabled: settings.proactiveEnabled, connected: conversation.channel?.readyState === "open", talking, settings })) return;
  try {
    conversation.speakUnprompted(`Powiedz maksymalnie dwa krótkie zdania o świeżo sprawdzonym wydarzeniu. Najpierw przedstaw potwierdzony fakt, potem oddzielnie dodaj własną, konkretną opinię i krótko ją uzasadnij. Możesz krytycznie ocenić skutki lub argumenty, ale zachowaj rzeczowość i życzliwość. Nie czytaj danych słowo w słowo i nie dodawaj niczego spoza przekazanych źródeł. Wydarzenie: ${item.title}. Fakt: ${item.fact}. Opinia do wykorzystania: ${item.opinion}. Źródła: ${item.sources.map(source => source.title).join("; ")}. Nie steruj urządzeniami.`);
    history.push(announcedAt);
    while (history.length > 12) history.shift();
    localStorage.setItem("iskra-proactive-history", JSON.stringify(history.map(date => date.toISOString())));
    announcedTopics.push({ topicKey: item.topicKey, announcedAt: announcedAt.toISOString() });
    while (announcedTopics.length > 24) announcedTopics.shift();
    localStorage.setItem("iskra-announced-news", JSON.stringify(announcedTopics));
  } catch {}
}
async function initialize() { configureSettings(); renderHome(); updateClock(); scheduleFaceAnimation(); setInterval(() => { fakeNow = Date.now(); updateClock(); maybeSpeakSpontaneously(); automaticNewsCheck(); }, 30_000); try { const status = await fetch("/api/status").then(response => response.json()); window.iskraApiConfigured = status.apiConfigured; $("#api-indicator").classList.toggle("ready", status.apiConfigured); $("#api-indicator").innerHTML = `<i></i>${status.apiConfigured ? "OpenAI gotowe" : "Tryb lokalny"}`; $("#api-key-status").textContent = status.apiConfigured ? "OPENAI_API_KEY znaleziony w procesie lokalnym." : "Nie znaleziono OPENAI_API_KEY. Demo jest gotowe."; } catch { window.iskraApiConfigured = false; setState("offline"); } }
initialize();
