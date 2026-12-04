import test from "node:test";
import assert from "node:assert/strict";
import { effectForEvent, isVisualEffect, weatherEffectForCondition } from "../simulator/public/effects.mjs";

test("visual situations map to a bounded expressive effect", () => {
  assert.equal(effectForEvent("tap"), "flower");
  assert.equal(effectForEvent("joke"), "laugh");
  assert.equal(effectForEvent("explanation"), "professor");
  assert.equal(effectForEvent("mail-check"), "mail");
  assert.equal(effectForEvent("weather-sunny"), "weather-sun");
  assert.equal(effectForEvent("weather-cloudy"), "weather-clouds");
  assert.equal(effectForEvent("weather-rain"), "weather-rain");
  assert.equal(effectForEvent("weather-wind"), "weather-wind");
  assert.equal(effectForEvent("weather-storm"), "weather-storm");
  assert.equal(effectForEvent("weather-snow"), "weather-snow");
  assert.equal(effectForEvent("music"), "music");
  assert.equal(effectForEvent("news"), "news");
  assert.equal(effectForEvent("sleep"), "sleep");
  assert.equal(effectForEvent("wake"), "wake");
  assert.equal(effectForEvent("celebration"), "celebrate");
  assert.equal(effectForEvent("strong-shake"), "stars");
  assert.equal(effectForEvent("unknown"), null);
});

test("AI visual-effect allowlist excludes arbitrary markup and unknown commands", () => {
  assert.equal(isVisualEffect("laugh"), true);
  assert.equal(isVisualEffect("professor"), true);
  assert.equal(isVisualEffect("mail"), true);
  assert.equal(isVisualEffect("weather-rain"), true);
  assert.equal(isVisualEffect("stars"), true);
  assert.equal(isVisualEffect("<svg/onload=alert(1)>"), false);
  assert.equal(isVisualEffect("dance-the-robot"), false);
  assert.equal(isVisualEffect(null), false);
});

test("weather conditions map to distinct full-screen visual effects", () => {
  assert.equal(weatherEffectForCondition("sunny"), "weather-sun");
  assert.equal(weatherEffectForCondition("cloudy"), "weather-clouds");
  assert.equal(weatherEffectForCondition("rain"), "weather-rain");
  assert.equal(weatherEffectForCondition("windy"), "weather-wind");
  assert.equal(weatherEffectForCondition("storm"), "weather-storm");
  assert.equal(weatherEffectForCondition("snow"), "weather-snow");
  assert.equal(weatherEffectForCondition("mixed"), "weather-mixed");
  assert.equal(weatherEffectForCondition("unknown"), null);
});

