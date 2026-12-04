import { createServer } from "node:http";
import { readFile } from "node:fs/promises";
import { extname, resolve, sep } from "node:path";
import { fileURLToPath } from "node:url";
import { createOpenAI } from "./openai.mjs";

const root = resolve(fileURLToPath(new URL("./public", import.meta.url)));
const openai = createOpenAI();
const mime = { ".html": "text/html; charset=utf-8", ".css": "text/css; charset=utf-8", ".mjs": "text/javascript; charset=utf-8", ".json": "application/json; charset=utf-8", ".svg": "image/svg+xml" };
async function body(req, limit = 120_000) {
  const chunks = [];
  let length = 0;
  for await (const chunk of req) { length += chunk.length; if (length > limit) throw Object.assign(Error("Request too large"), { status: 413, code: "too_large" }); chunks.push(chunk); }
  return Buffer.concat(chunks).toString();
}
function send(res, status, value, type = "application/json; charset=utf-8") { res.writeHead(status, { "Content-Type": type, "Cache-Control": "no-store", "X-Content-Type-Options": "nosniff" }); res.end(type.startsWith("application/json") ? JSON.stringify(value) : value); }
function localRequest(req) {
  const origin = req.headers.origin;
  if (!origin) return true;
  try { const url = new URL(origin); return url.hostname === "127.0.0.1" && Number(url.port) === Number(process.env.ISKRA_PORT || 4173); } catch { return false; }
}
const server = createServer(async (req, res) => {
  if (!localRequest(req)) return send(res, 403, { error: "forbidden" });
  const url = new URL(req.url, "http://127.0.0.1");
  try {
    if (req.method === "GET" && url.pathname === "/api/status") return send(res, 200, { apiConfigured: openai.isConfigured });
    if (req.method === "GET" && url.pathname === "/api/contract") return send(res, 200, await readFile(resolve(root, "../../contracts/iskra.json"), "utf8"));
    if (req.method === "GET" && ["/home.mjs", "/behavior.mjs"].includes(url.pathname)) return send(res, 200, await readFile(resolve(root, "..", url.pathname.slice(1)), "utf8"), mime[".mjs"]);
    if (req.method === "POST" && url.pathname === "/api/realtime/session") {
      if (!req.headers["content-type"]?.startsWith("application/sdp")) return send(res, 400, { error: "invalid_content_type" });
      const answer = await openai.createRealtimeSession(await body(req));
      return send(res, 200, answer, "application/sdp");
    }
    if (req.method === "POST" && url.pathname === "/api/news") {
      if (!req.headers["content-type"]?.includes("application/json")) return send(res, 400, { error: "invalid_content_type" });
      let payload;
      try { payload = JSON.parse(await body(req, 2048)); } catch (error) { return send(res, error.status ?? 400, { error: error.code ?? "invalid_json" }); }
      return send(res, 200, await openai.getNews(payload.region));
    }
    if (req.method === "POST" && url.pathname === "/api/weather") {
      if (!req.headers["content-type"]?.includes("application/json")) return send(res, 400, { error: "invalid_content_type" });
      let payload;
      try { payload = JSON.parse(await body(req, 2048)); } catch (error) { return send(res, error.status ?? 400, { error: error.code ?? "invalid_json" }); }
      return send(res, 200, await openai.getWeather(payload.location));
    }
    if (req.method !== "GET") return send(res, 404, { error: "not_found" });
    const relative = url.pathname === "/" ? "index.html" : decodeURIComponent(url.pathname.slice(1));
    const file = resolve(root, relative);
    if (!file.startsWith(`${root}${sep}`) && file !== root) return send(res, 404, { error: "not_found" });
    return send(res, 200, await readFile(file, "utf8"), mime[extname(file)] ?? "application/octet-stream");
  } catch (error) {
    const status = error.status ?? (error.code === "ENOENT" ? 404 : 502);
    return send(res, status, { error: error.code ?? "request_failed", message: status === 401 || status === 429 || status === 503 ? error.message : "Żądanie nie powiodło się." });
  }
});

const host = "127.0.0.1";
const port = Number(process.env.ISKRA_PORT || 4173);
server.listen(port, host, () => process.stdout.write(`ISKRA działa pod http://${host}:${server.address().port}\n`));
server.on("error", error => { process.stderr.write(`Nie można uruchomić ISKRY na porcie ${port}: ${error.message}\n`); process.exitCode = 1; });

