export function inQuietHours(date, start = "22:00", end = "08:00", timeZone = "Europe/Warsaw") {
  const parts = new Intl.DateTimeFormat("en-GB", { timeZone, hour: "2-digit", minute: "2-digit", hourCycle: "h23" }).formatToParts(date);
  const now = Number(parts.find(part => part.type === "hour").value) * 60 + Number(parts.find(part => part.type === "minute").value);
  const parse = value => { const [hour, minute] = value.split(":").map(Number); return hour * 60 + minute; };
  const from = parse(start);
  const until = parse(end);
  return from > until ? now >= from || now < until : now >= from && now < until;
}

export function maySpeakUnprompted({ now, history, muted, enabled, connected, talking, settings }) {
  const nowDate = now instanceof Date ? now : new Date(now);
  if (!Number.isFinite(nowDate.getTime()) || !enabled || muted || !connected || talking || inQuietHours(nowDate, settings.quietHours.start, settings.quietHours.end, settings.timezone)) return false;
  const dayFormatter = new Intl.DateTimeFormat("en-CA", { timeZone: settings.timezone, year: "numeric", month: "2-digit", day: "2-digit" });
  const today = dayFormatter.format(nowDate);
  const todayHistory = (Array.isArray(history) ? history : [])
    .map(timestamp => timestamp instanceof Date ? timestamp : new Date(timestamp))
    .filter(timestamp => Number.isFinite(timestamp.getTime()) && dayFormatter.format(timestamp) === today)
    .sort((a, b) => a.getTime() - b.getTime());
  if (todayHistory.length >= settings.maxUnpromptedPerDay) return false;
  return todayHistory.length === 0 || nowDate.getTime() - todayHistory.at(-1).getTime() >= settings.minimumUnpromptedIntervalMinutes * 60_000;
}

export function dueNewsSlot(date, completedSlots = [], timeZone = "Europe/Warsaw") {
  const parts = new Intl.DateTimeFormat("en-CA", { timeZone, year: "numeric", month: "2-digit", day: "2-digit", hour: "2-digit", minute: "2-digit", hourCycle: "h23" }).formatToParts(date);
  const values = Object.fromEntries(parts.map(part => [part.type, part.value]));
  const day = `${values.year}-${values.month}-${values.day}`;
  const minutes = Number(values.hour) * 60 + Number(values.minute);
  const due = minutes >= 17 * 60 + 30 ? "evening" : minutes >= 10 * 60 + 30 ? "morning" : null;
  return due && !completedSlots.includes(`${day}:${due}`) ? `${day}:${due}` : null;
}

