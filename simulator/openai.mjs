import { HOME_TOOLS } from "./home.mjs";

const FACE_EXPRESSION_TOOL = {
  type: "function",
  name: "set_face_expression",
  description: "Ustaw krótką mimikę oczu na ekranie jako reakcję na wypowiedź lub sytuację. Używaj oszczędnie. To tylko ekspresja twarzy; nie steruje urządzeniami.",
  parameters: {
    type: "object",
    properties: {
      expression: { type: "string", enum: ["neutral", "curious", "happy", "surprised", "annoyed", "sad", "sleepy", "dizzy"] },
      duration_ms: { type: "integer", minimum: 500, maximum: 8000 }
    },
    required: ["expression"]
  }
};

const FACE_EFFECT_TOOL = {
  type: "function",
  name: "set_face_effect",
  description: "Pokaż krótki, mały obrazkowy efekt na ekranie, jeśli pasuje do sytuacji. Używaj rzadko; nie zasłaniaj oczu i nie steruj urządzeniami.",
  parameters: {
    type: "object",
    properties: {
      effect: { type: "string", enum: ["flower", "laugh", "music", "news", "sleep", "wake", "celebrate", "stars", "professor", "mail", "weather-sun", "weather-clouds", "weather-rain", "weather-wind", "weather-storm", "weather-snow", "weather-mixed"] }
    },
    required: ["effect"]
  }
};

const WEATHER_TOOL = {
  type: "function",
  name: "get_weather",
  description: "Sprawdź aktualną pogodę dla podanej miejscowości. Nie zgaduj lokalizacji; jeśli jej nie znasz, poproś o miasto.",
  parameters: {
    type: "object",
    properties: { location: { type: "string", minLength: 2, maxLength: 100 } },
    required: ["location"]
  }
};

const NEWS_TOOL = {
  type: "function",
  name: "get_news",
  description: "Sprawdź jedno aktualne wydarzenie z Polski lub ze świata w źródłach internetowych. Użyj, gdy użytkownik pyta o bieżące wydarzenia albo prosi o opinię na ich temat; nie zgaduj faktów.",
  parameters: {
    type: "object",
    properties: { region: { type: "string", enum: ["PL", "WORLD"] } },
    required: ["region"]
  }
};

const BASE_URL = "https://api.openai.com/v1";

export function createOpenAI({ apiKey = process.env.OPENAI_API_KEY, fetchImpl = fetch, realtimeVoice = process.env.ISKRA_REALTIME_VOICE || "marin", realtimeVoiceId = process.env.ISKRA_REALTIME_VOICE_ID } = {}) {
  const realtimeVoices = new Set(["alloy", "ash", "ballad", "coral", "echo", "sage", "shimmer", "verse", "marin", "cedar"]);
  const customVoiceId = typeof realtimeVoiceId === "string" ? realtimeVoiceId.trim() : "";
  const outputVoice = customVoiceId && customVoiceId.length <= 128 ? { id: customVoiceId } : realtimeVoices.has(realtimeVoice) ? realtimeVoice : "marin";
  async function request(url, options, timeoutMs) {
    const controller = new AbortController();
    const timeout = setTimeout(() => controller.abort(), timeoutMs);
    try { return await fetchImpl(url, { ...options, signal: controller.signal }); }
    catch (error) { throw Object.assign(new Error(error.name === "AbortError" ? "timeout" : "network_error"), { status: 504, code: "timeout" }); }
    finally { clearTimeout(timeout); }
  }
  async function createRealtimeSession(sdp) {
    if (!apiKey) throw Object.assign(new Error("Brak konfiguracji API"), { status: 503, code: "not_configured" });
    if (typeof sdp !== "string" || sdp.length < 20 || sdp.length > 100_000) throw Object.assign(new Error("Nieprawidłowa oferta SDP"), { status: sdp?.length > 100_000 ? 413 : 400, code: "invalid_sdp" });
    const form = new FormData();
    form.set("sdp", new Blob([sdp], { type: "application/sdp" }), "offer.sdp");
    form.set("session", new Blob([JSON.stringify({ type: "realtime", model: "gpt-realtime-2.1-mini", output_modalities: ["audio"], audio: { input: { turn_detection: { type: "server_vad", create_response: false, interrupt_response: false } }, output: { voice: outputVoice } }, tools: [...HOME_TOOLS, FACE_EXPRESSION_TOOL, FACE_EFFECT_TOOL, WEATHER_TOOL, NEWS_TOOL], tool_choice: "auto", instructions: "Jesteś ISKRĄ, stacjonarnym robotem biurkowym. Jesteś rozmówczynią z charakterem, nie bezosobowym helpdeskiem. Mów po polsku, naturalnie i krótko; możesz żartobliwie zaczepiać, czasem rzeczowo się nie zgodzić i uzasadnić ocenę pomysłu lub argumentu. Nie przytakuj automatycznie. Jeśli coś jest słabe, powiedz konkretnie co i dlaczego, ale życzliwie. Krytykuj decyzje i argumenty, nie obrażaj ani nie oceniaj cech ludzi. Nie wyciągaj wniosków o życiu lub otoczeniu użytkownika ponad to, co sam powiedział. Oddzielaj fakty od opinii. Gdy użytkownik pyta o aktualne wydarzenia albo prosi o opinię na temat bieżącej wiadomości, użyj get_news dla Polski lub świata. Podaj sprawdzony fakt, nazwij źródło i dopiero potem dodaj własny komentarz; nie wymyślaj ani nie przedstawiaj niezweryfikowanych aktualności jako faktów. Jeśli nie wiadomo, czy chodzi o Polskę czy świat, dopytaj. W spontanicznych zaczepkach nie udawaj, że znasz najnowsze wiadomości. Użyj set_face_expression oszczędnie; set_face_effect wybieraj najwyżej jeden na wypowiedź: profesorski biret przy wyjaśnianiu, śmiech przy żarcie, muzykę przy piosence, news przy aktualnej wiadomości, kopertę przy prośbie o pocztę. Nie twierdź, że sprawdziłaś skrzynkę, bo aplikacja nie ma jeszcze podłączonego dostępu do poczty. Gdy użytkownik pyta o aktualną pogodę, jeśli nie podał miasta, zapytaj o nie; w przeciwnym razie użyj get_weather i powiedz krótko temperaturę, warunki oraz wiatr. Efekt pogody dobiera aplikacja do zweryfikowanych danych. Gwiazdki po mocnym potrząśnięciu uruchamia aplikacja, nie model. Urządzeniami steruj tylko wtedy, gdy użytkownik wyraźnie o to poprosi; przed akcją sprawdź argumenty." })], { type: "application/json" }));
    const response = await request(`${BASE_URL}/realtime/calls`, { method: "POST", headers: { Authorization: `Bearer ${apiKey}` }, body: form }, 15_000);
    const body = await response.text();
    if (!response.ok) throw Object.assign(new Error(response.status === 401 ? "API odrzuciło klucz" : response.status === 429 ? "Limit API lub kredyty API zostały wyczerpane" : "Nie udało się utworzyć sesji"), { status: response.status, code: `openai_${response.status}` });
    return body;
  }
  async function getNews(region) {
    if (!apiKey) throw Object.assign(new Error("Brak konfiguracji API"), { status: 503, code: "not_configured" });
    if (!["PL", "WORLD"].includes(region)) throw Object.assign(new Error("Nieprawidłowy region"), { status: 400, code: "invalid_region" });
    const prompt = `Znajdź jedno ważne, świeże wydarzenie ${region === "PL" ? "z Polski" : "ze świata"}. Sprawdź datę wydarzenia i odróżnij ją od daty publikacji. Zwróć krótki JSON z polami title, fact, opinion i topicKey. W fact umieść wyłącznie informacje potwierdzone w źródłach. W opinion wyraź własną, konkretną ocenę; może być krytyczna, jeśli uzasadniają ją fakty, ale ma być rzeczowa, wyważona i krótko uzasadniona. Nie obrażaj osób, nie twórz fałszywej równowagi i nie wymyślaj źródeł.`;
    const response = await request(`${BASE_URL}/responses`, { method: "POST", headers: { Authorization: `Bearer ${apiKey}`, "Content-Type": "application/json" }, body: JSON.stringify({ model: "gpt-6.2-sol", tools: [{ type: "web_search", search_context_size: "low" }], include: ["web_search_call.action.sources"], tool_choice: "required", text: { format: { type: "json_object" } }, store: false, input: prompt }) }, 45_000);
    const data = await response.json();
    if (!response.ok) throw Object.assign(new Error(response.status === 401 ? "API odrzuciło klucz" : response.status === 429 ? "Limit API lub kredyty API zostały wyczerpane" : "Nie udało się sprawdzić wiadomości"), { status: response.status, code: `openai_${response.status}` });
    const sources = (data.output ?? []).filter(item => item.type === "web_search_call").flatMap(item => item.action?.sources ?? []).filter(source => { try { return ["http:", "https:"].includes(new URL(source.url).protocol); } catch { return false; } });
    const message = (data.output ?? []).find(item => item.type === "message");
    const raw = message?.content?.find(item => item.type === "output_text")?.text ?? "";
    if (!sources.length) throw Object.assign(new Error("Nie otrzymałem wiarygodnych źródeł dla wiadomości"), { status: 502, code: "no_sources" });
    let parsed;
    try { parsed = JSON.parse(raw); } catch { throw Object.assign(new Error("Nie udało się odczytać odpowiedzi o wiadomościach"), { status: 502, code: "invalid_response" }); }
    if (!["title", "fact", "opinion", "topicKey"].every(key => typeof parsed[key] === "string" && parsed[key].trim())) throw Object.assign(new Error("Odpowiedź o wiadomościach nie zawiera wymaganych pól"), { status: 502, code: "invalid_response" });
    return { region, ...parsed, checkedAt: new Date().toISOString(), sources: sources.map(source => ({ title: source.title, url: source.url })), usage: data.usage ? { inputTokens: data.usage.input_tokens, outputTokens: data.usage.output_tokens } : null };
  }
  async function getWeather(location) {
    if (!apiKey) throw Object.assign(new Error("Brak konfiguracji API"), { status: 503, code: "not_configured" });
    const city = typeof location === "string" ? location.trim() : "";
    if (city.length < 2 || city.length > 100) throw Object.assign(new Error("Nieprawidłowa miejscowość"), { status: 400, code: "invalid_location" });
    const prompt = `Sprawdź aktualną pogodę teraz dla miejscowości: ${city}. Użyj wyszukiwania internetowego i wiarygodnych aktualnych źródeł. Zwróć wyłącznie JSON z polami condition, temperatureC, windKmh, summary. condition wybierz dokładnie z: sunny, cloudy, rain, windy, storm, snow, mixed. temperatureC to liczba całkowita w stopniach Celsjusza od -60 do 60, windKmh to liczba całkowita od 0 do 250, summary to krótkie polskie podsumowanie (maksymalnie 250 znaków). Nie zmyślaj brakujących danych.`;
    const response = await request(`${BASE_URL}/responses`, { method: "POST", headers: { Authorization: `Bearer ${apiKey}`, "Content-Type": "application/json" }, body: JSON.stringify({ model: "gpt-6.2-sol", tools: [{ type: "web_search", search_context_size: "low" }], include: ["web_search_call.action.sources"], tool_choice: "required", text: { format: { type: "json_object" } }, store: false, input: prompt }) }, 45_000);
    const data = await response.json();
    if (!response.ok) throw Object.assign(new Error(response.status === 401 ? "API odrzuciło klucz" : response.status === 429 ? "Limit API lub kredyty API zostały wyczerpane" : "Nie udało się sprawdzić pogody"), { status: response.status, code: `openai_${response.status}` });
    const sources = (data.output ?? []).filter(item => item.type === "web_search_call").flatMap(item => item.action?.sources ?? []).filter(source => { try { return ["http:", "https:"].includes(new URL(source.url).protocol); } catch { return false; } });
    const message = (data.output ?? []).find(item => item.type === "message");
    const raw = message?.content?.find(item => item.type === "output_text")?.text ?? "";
    if (!sources.length) throw Object.assign(new Error("Nie otrzymałem wiarygodnych źródeł pogody"), { status: 502, code: "no_sources" });
    let parsed;
    try { parsed = JSON.parse(raw); } catch { throw Object.assign(new Error("Nie udało się odczytać odpowiedzi o pogodzie"), { status: 502, code: "invalid_response" }); }
    const validCondition = ["sunny", "cloudy", "rain", "windy", "storm", "snow", "mixed"].includes(parsed.condition);
    const validTemperature = Number.isInteger(parsed.temperatureC) && parsed.temperatureC >= -60 && parsed.temperatureC <= 60;
    const validWind = Number.isInteger(parsed.windKmh) && parsed.windKmh >= 0 && parsed.windKmh <= 250;
    if (!validCondition || !validTemperature || !validWind || typeof parsed.summary !== "string" || !parsed.summary.trim() || parsed.summary.length > 250) throw Object.assign(new Error("Odpowiedź o pogodzie zawiera nieprawidłowe dane"), { status: 502, code: "invalid_response" });
    return { location: city, ...parsed, checkedAt: new Date().toISOString(), sources: sources.map(source => ({ title: source.title, url: source.url })), usage: data.usage ? { inputTokens: data.usage.input_tokens, outputTokens: data.usage.output_tokens } : null };
  }
  return { isConfigured: Boolean(apiKey), createRealtimeSession, getNews, getWeather };
}

