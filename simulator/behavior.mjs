export function inQuietHours(date, start = "22:00", end = "08:00", timeZone = "Europe/Warsaw") {
  const parts = new Intl.DateTimeFormat("en-GB", { timeZone, hour: "2-digit", minute: "2-digit", hourCycle: "h23" }).formatToParts(date);
  const now = Number(parts.find(part => part.type === "hour").value) * 60 + Number(parts.find(part => part.type === "minute").value);
  const parse = value => { const [hour, minute] = value.split(":").map(Number); return hour * 60 + minute; };
  const from = parse(start);
  const until = parse(end);
  return from > until ? now >= from || now < until : now >= from && now < until;
}

export function maySpeakUnprompted({ now, history, muted, enabled, connected, talking, settings }) {
  if (!enabled || muted || !connected || talking || inQuietHours(now, settings.quietHours.start, settings.quietHours.end, settings.timezone)) return false;
  const today = new Intl.DateTimeFormat("en-CA", { timeZone: settings.timezone, year: "numeric", month: "2-digit", day: "2-digit" }).format(now);
  const todayHistory = history.filter(timestamp => new Intl.DateTimeFormat("en-CA", { timeZone: settings.timezone, year: "numeric", month: "2-digit", day: "2-digit" }).format(timestamp) === today);
  if (todayHistory.length >= settings.maxUnpromptedPerDay) return false;
  return todayHistory.length === 0 || now - todayHistory.at(-1) >= settings.minimumUnpromptedIntervalMinutes * 60_000;
}

export function dueNewsSlot(date, completedSlots = [], timeZone = "Europe/Warsaw") {
  const parts = new Intl.DateTimeFormat("en-CA", { timeZone, year: "numeric", month: "2-digit", day: "2-digit", hour: "2-digit", minute: "2-digit", hourCycle: "h23" }).formatToParts(date);
  const values = Object.fromEntries(parts.map(part => [part.type, part.value]));
  const day = `${values.year}-${values.month}-${values.day}`;
  const minutes = Number(values.hour) * 60 + Number(values.minute);
  const due = minutes >= 17 * 60 + 30 ? "evening" : minutes >= 10 * 60 + 30 ? "morning" : null;
  return due && !completedSlots.includes(`${day}:${due}`) ? `${day}:${due}` : null;
}

