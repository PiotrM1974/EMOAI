import test from "node:test";
import assert from "node:assert/strict";
import { dueNewsSlot, inQuietHours, maySpeakUnprompted } from "../simulator/behavior.mjs";

const settings = { timezone: "Europe/Warsaw", quietHours: { start: "22:00", end: "08:00" }, maxUnpromptedPerDay: 3, minimumUnpromptedIntervalMinutes: 45 };

test("spontaneous speech is blocked during Warsaw quiet hours", () => {
  assert.equal(inQuietHours(new Date("2026-12-04T22:00:00+01:00")), true);
  assert.equal(inQuietHours(new Date("2026-12-04T08:00:00+01:00")), false);
});

test("spontaneous speech respects enablement, daily count, and cooldown", () => {
  const now = new Date("2026-12-04T12:00:00+01:00");
  const canSpeak = overrides => maySpeakUnprompted({ now, history: [], muted: false, enabled: true, connected: true, talking: false, settings, ...overrides });
  assert.equal(canSpeak({}), true);
  assert.equal(canSpeak({ enabled: false }), false);
  assert.equal(canSpeak({ history: [new Date("2026-12-04T11:30:00+01:00")] }), false);
  assert.equal(canSpeak({ history: [new Date("2026-12-04T10:00:00+01:00"), new Date("2026-12-04T10:50:00+01:00"), new Date("2026-12-04T11:40:00+01:00")] }), false);
});

test("automatic news refresh returns one due Warsaw slot at a time", () => {
  assert.equal(dueNewsSlot(new Date("2026-12-04T09:00:00+01:00"), []), null);
  assert.equal(dueNewsSlot(new Date("2026-12-04T11:00:00+01:00"), []), "2026-12-04:morning");
  assert.equal(dueNewsSlot(new Date("2026-12-04T19:00:00+01:00"), ["2026-12-04:morning"]), "2026-12-04:evening");
  assert.equal(dueNewsSlot(new Date("2026-12-04T19:00:00+01:00"), ["2026-12-04:morning", "2026-12-04:evening"]), null);
});

