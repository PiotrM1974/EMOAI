import test from "node:test";
import assert from "node:assert/strict";
import { createOpenAI } from "../simulator/openai.mjs";

test("Realtime call keeps the model key server-side and configures expressive face tools", async () => {
  let request;
  const api = createOpenAI({ apiKey: "local-test-key", fetchImpl: async (url, options) => { request = { url, options }; return new Response("fake-sdp-answer", { status: 200 }); } });
  const answer = await api.createRealtimeSession("v=0\r\no=- 1 1 IN IP4 127.0.0.1\r\ns=test\r\nt=0 0\r\n");
  const form = request.options.body;
  const session = JSON.parse(await form.get("session").text());
  assert.equal(answer, "fake-sdp-answer");
  assert.equal(request.url, "https://api.openai.com/v1/realtime/calls");
  assert.equal(request.options.headers.Authorization, "Bearer local-test-key");
  assert.deepEqual(session.output_modalities, ["audio"]);
  assert.equal(session.model, "gpt-realtime-2.1-mini");
  assert.deepEqual(session.tools.map(tool => tool.name), ["hue_set", "tv_set", "play_set", "cinema_scene", "set_face_expression", "set_face_effect", "get_weather", "get_news"]);
  assert.deepEqual(session.tools.find(tool => tool.name === "set_face_effect").parameters.properties.effect.enum, ["flower", "laugh", "music", "news", "sleep", "wake", "celebrate", "stars", "professor", "mail", "weather-sun", "weather-clouds", "weather-rain", "weather-wind", "weather-storm", "weather-snow", "weather-mixed"]);
  assert.equal(session.tools.find(tool => tool.name === "get_weather").parameters.properties.location.minLength, 2);
  assert.deepEqual(session.tools.find(tool => tool.name === "get_news").parameters.properties.region.enum, ["PL", "WORLD"]);
  assert.match(session.instructions, /set_face_effect wybieraj najwyżej jeden na wypowiedź/);
  assert.match(session.instructions, /profesorski biret/);
  assert.match(session.instructions, /nie przytakuj automatycznie/);
  assert.match(session.instructions, /użyj get_news/);
});

test("weather lookup requires a location and returns sourced current conditions", async () => {
  let request;
  const api = createOpenAI({ apiKey: "local-test-key", fetchImpl: async (url, options) => {
    request = { url, options };
    return Response.json({ output: [
      { type: "web_search_call", action: { sources: [{ title: "Pogoda — źródło testowe", url: "https://example.com/weather" }] } },
      { type: "message", content: [{ type: "output_text", text: JSON.stringify({ condition: "rain", temperatureC: 6, windKmh: 22, summary: "Przelotny deszcz, 6°C, wiatr 22 km/h." }) }] }
    ] });
  } });
  const result = await api.getWeather("Warszawa");
  assert.equal(request.url, "https://api.openai.com/v1/responses");
  assert.match(JSON.parse(request.options.body).input, /Warszawa/);
  assert.equal(result.condition, "rain");
  assert.equal(result.temperatureC, 6);
  assert.equal(result.sources[0].url, "https://example.com/weather");
  await assert.rejects(api.getWeather(" "), { code: "invalid_location" });
});

test("news lookup accepts only PL or WORLD and requires a valid source", async () => {
  let request;
  const api = createOpenAI({ apiKey: "local-test-key", fetchImpl: async (url, options) => {
    request = { url, options };
    return Response.json({ output: [
      { type: "web_search_call", action: { sources: [{ title: "Źródło testowe", url: "https://example.com/news" }] } },
      { type: "message", content: [{ type: "output_text", text: JSON.stringify({ title: "Test", fact: "Fakt", opinion: "Opinia", topicKey: "test" }) }] }
    ], usage: { input_tokens: 4, output_tokens: 5 } });
  } });
  const result = await api.getNews("WORLD");
  assert.equal(JSON.parse(request.options.body).model, "gpt-6.2-sol");
  assert.deepEqual(JSON.parse(request.options.body).text.format, { type: "json_object" });
  assert.equal(result.region, "WORLD");
  assert.equal(result.sources[0].url, "https://example.com/news");
  await assert.rejects(api.getNews("LOCAL"), { code: "invalid_region" });
  const noSourceApi = createOpenAI({ apiKey: "local-test-key", fetchImpl: async () => Response.json({ output: [
    { type: "web_search_call", action: { sources: [{ title: "Invalid", url: "javascript:alert(1)" }] } },
    { type: "message", content: [{ type: "output_text", text: JSON.stringify({ title: "Test", fact: "Fakt", opinion: "Opinia", topicKey: "test" }) }] }
  ] }) });
  await assert.rejects(noSourceApi.getNews("PL"), { code: "no_sources" });
});

test("Realtime sessions can use an approved custom voice ID", async () => {
  let session;
  const api = createOpenAI({ apiKey: "local-test-key", realtimeVoiceId: "voice_iskra_123", fetchImpl: async (url, options) => {
    session = JSON.parse(await options.body.get("session").text());
    return new Response("fake-sdp-answer", { status: 200 });
  } });
  await api.createRealtimeSession("v=0\r\no=- 1 1 IN IP4 127.0.0.1\r\ns=test\r\nt=0 0\r\n");
  assert.deepEqual(session.audio.output.voice, { id: "voice_iskra_123" });
});

