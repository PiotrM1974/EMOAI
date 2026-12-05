import { createServer } from "node:http";
import { mkdir, readFile, unlink, writeFile } from "node:fs/promises";
import { spawn } from "node:child_process";
import { extname, resolve, sep } from "node:path";
import { fileURLToPath } from "node:url";
import { createOpenAI } from "./openai.mjs";

const root = resolve(fileURLToPath(new URL("./public", import.meta.url)));
const secretDirectory = resolve(fileURLToPath(new URL("../.local-secrets/", import.meta.url)));
const apiKeyFile = resolve(secretDirectory, "openai-key.dpapi");
const host = "127.0.0.1";
const port = Number(process.env.ISKRA_PORT || 4173);
let openai = createOpenAI();
let apiKeySource = openai.isConfigured ? "environment" : "none";
const mime = { ".html": "text/html; charset=utf-8", ".css": "text/css; charset=utf-8", ".mjs": "text/javascript; charset=utf-8", ".json": "application/json; charset=utf-8", ".svg": "image/svg+xml" };
function runPowerShell(script, input) {
  if (process.platform !== "win32") throw Object.assign(Error("Windows DPAPI is unavailable"), { code: "secure_store_unavailable" });
  return new Promise((resolvePromise, reject) => {
    const child = spawn("powershell.exe", ["-NoLogo", "-NoProfile", "-NonInteractive", "-Command", script], { windowsHide: true, stdio: ["pipe", "pipe", "pipe"] });
    let stdout = "";
    child.stdout.setEncoding("utf8").on("data", chunk => { stdout += chunk; });
    child.stderr.resume();
    child.once("error", () => reject(Object.assign(Error("Windows DPAPI is unavailable"), { code: "secure_store_unavailable" })));
    child.once("close", code => code === 0 ? resolvePromise(stdout.trim()) : reject(Object.assign(Error("Windows DPAPI operation failed"), { code: "secure_store_failed" })));
    child.stdin.end(input);
  });
}
const encryptApiKey = key => runPowerShell("$ErrorActionPreference='Stop'; $plain = [Console]::In.ReadToEnd(); $secure = ConvertTo-SecureString -String $plain -AsPlainText -Force; ConvertFrom-SecureString $secure", key);
const decryptApiKey = encrypted => runPowerShell("$ErrorActionPreference='Stop'; $cipher = [Console]::In.ReadToEnd().Trim(); $secure = ConvertTo-SecureString -String $cipher; $ptr = [Runtime.InteropServices.Marshal]::SecureStringToBSTR($secure); try { [Console]::Out.Write([Runtime.InteropServices.Marshal]::PtrToStringBSTR($ptr)) } finally { [Runtime.InteropServices.Marshal]::ZeroFreeBSTR($ptr) }", encrypted);
async function loadSavedApiKey() {
  let encrypted;
  try { encrypted = await readFile(apiKeyFile, "utf8"); }
  catch (error) { if (error.code === "ENOENT") return null; throw error; }
  return decryptApiKey(encrypted);
}
try {
  const savedKey = await loadSavedApiKey();
  if (savedKey) { openai = createOpenAI({ apiKey: savedKey }); apiKeySource = "saved"; }
} catch {
  process.stderr.write("Nie udało się odczytać lokalnego klucza OpenAI. Możesz wprowadzić go ponownie w ustawieniach.\n");
}
function apiStatus() { return { apiConfigured: openai.isConfigured, apiKeySource }; }
function isKeySettingsOrigin(req) { return req.headers.origin === `http://${host}:${port}`; }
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
    if (req.method === "GET" && url.pathname === "/api/status") return send(res, 200, apiStatus());
    if (url.pathname === "/api/key" && req.method === "POST") {
      if (!isKeySettingsOrigin(req)) return send(res, 403, { error: "forbidden" });
      if (!req.headers["content-type"]?.includes("application/json")) return send(res, 400, { error: "invalid_content_type" });
      let payload;
      try { payload = JSON.parse(await body(req, 2048)); } catch (error) { return send(res, error.status ?? 400, { error: error.code ?? "invalid_json" }); }
      const key = typeof payload?.apiKey === "string" ? payload.apiKey.trim() : "";
      if (key.length < 20 || key.length > 512 || /\s/.test(key) || !/^[\x21-\x7e]+$/.test(key)) return send(res, 400, { error: "invalid_api_key", message: "Klucz ma nieprawidłowy format lub długość." });
      try {
        const encrypted = await encryptApiKey(key);
        await mkdir(secretDirectory, { recursive: true });
        await writeFile(apiKeyFile, `${encrypted}\n`, { encoding: "utf8", mode: 0o600 });
        openai = createOpenAI({ apiKey: key });
        apiKeySource = "saved";
        return send(res, 200, apiStatus());
      } catch {
        return send(res, 503, { error: "secure_store_failed", message: "Nie udało się bezpiecznie zapisać klucza w Windows. Klucz nie został zapisany." });
      }
    }
    if (url.pathname === "/api/key" && req.method === "DELETE") {
      if (!isKeySettingsOrigin(req)) return send(res, 403, { error: "forbidden" });
      try { await unlink(apiKeyFile); } catch (error) { if (error.code !== "ENOENT") return send(res, 500, { error: "key_remove_failed", message: "Nie udało się usunąć zapisanego klucza." }); }
      openai = createOpenAI();
      apiKeySource = openai.isConfigured ? "environment" : "none";
      return send(res, 200, apiStatus());
    }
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

server.listen(port, host, () => process.stdout.write(`ISKRA działa pod http://${host}:${server.address().port}\n`));
server.on("error", error => { process.stderr.write(`Nie można uruchomić ISKRY na porcie ${port}: ${error.message}\n`); process.exitCode = 1; });
