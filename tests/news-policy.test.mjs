import test from "node:test";
import assert from "node:assert/strict";

const policy = await import("../simulator/behavior.mjs");

test("automatic commentary accepts fresh sourced topics and rejects expired results", () => {
  assert.equal(typeof policy.canAnnounceNews, "function", "automatic commentary needs a freshness check");
  const now = new Date("2026-12-05T19:00:00+01:00");
  const news = { topicKey: "budget-vote", checkedAt: "2026-12-05T08:00:00+01:00" };
  assert.equal(policy.canAnnounceNews(news, { now, expiryHours: 12 }), true);
  assert.equal(policy.canAnnounceNews({ ...news, checkedAt: "2026-12-05T06:59:59+01:00" }, { now, expiryHours: 12 }), false);
  assert.equal(policy.canAnnounceNews({ ...news, topicKey: " " }, { now, expiryHours: 12 }), false);
  assert.equal(policy.canAnnounceNews({ ...news, checkedAt: "bad-date" }, { now, expiryHours: 12 }), false);
});

test("automatic commentary does not repeat a recently announced topic", () => {
  const now = new Date("2026-12-05T19:00:00+01:00");
  const news = { topicKey: "Budget Vote", checkedAt: "2026-12-05T18:59:00+01:00" };
  const history = [{ topicKey: " budget   vote ", announcedAt: "2026-12-05T12:00:00+01:00" }];
  assert.equal(policy.canAnnounceNews(news, { now, expiryHours: 12, announcedTopics: history }), false);
  assert.equal(policy.canAnnounceNews(news, { now, expiryHours: 12, announcedTopics: [{ topicKey: "budget vote", announcedAt: "2026-12-05T06:59:59+01:00" }] }), true);
  assert.equal(policy.canAnnounceNews(news, { now, expiryHours: 12, announcedTopics: [{ topicKey: "budget vote", announcedAt: "bad-date" }] }), true);
});

test("daily automatic news refresh limit can disable refresh or retain one or two slots", () => {
  const beforeNews = new Date("2026-12-05T09:00:00+01:00");
  const morning = new Date("2026-12-05T11:00:00+01:00");
  const evening = new Date("2026-12-05T19:00:00+01:00");
  assert.equal(policy.dueNewsSlot(beforeNews, [], "Europe/Warsaw", 2), null);
  assert.equal(policy.dueNewsSlot(morning, [], "Europe/Warsaw", 1), null);
  assert.equal(policy.dueNewsSlot(evening, [], "Europe/Warsaw", 1), "2026-12-05:evening");
  assert.equal(policy.dueNewsSlot(morning, [], "Europe/Warsaw", 2), "2026-12-05:morning");
  assert.equal(policy.dueNewsSlot(evening, [], "Europe/Warsaw", 0), null);
});
