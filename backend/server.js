import http from "node:http";
import { search } from "./search.js";

if (!process.env.ANTHROPIC_API_KEY) {
  console.error("Set ANTHROPIC_API_KEY first");
  process.exit(1);
}
const hits = new Map();
setInterval(() => hits.clear(), 60_000).unref();

const send = (res, code, body) => {
  res.writeHead(code, { "content-type": "application/json" });
  res.end(JSON.stringify(body));
};

http.createServer(async (req, res) => {
  if (req.method !== "POST" || req.url !== "/search") return send(res, 404, { error: "Not found" });
  if (process.env.ACCESS_TOKEN && req.headers["x-access-token"] !== process.env.ACCESS_TOKEN)
    return send(res, 401, { error: "Wrong access token" });
  const ip = req.socket.remoteAddress;
  hits.set(ip, (hits.get(ip) ?? 0) + 1);
  if (hits.get(ip) > 10) return send(res, 429, { error: "Too many searches, wait a minute" });
  try {
    let body = "";
    for await (const chunk of req) {
      body += chunk;
      if (body.length > 2000) return send(res, 413, { error: "Request too large" });
    }
    const d = JSON.parse(body);
    send(res, 200, await search({
      query: String(d.query ?? "").slice(0, 200),
      difficulty: String(d.difficulty ?? ""),
      gamemode: String(d.gamemode ?? ""),
      underrated: d.underrated === true,
      similarTo: Number.isInteger(d.similarTo) && d.similarTo > 0 ? d.similarTo : 0,
    }));
  } catch (e) {
    console.error(e);
    send(res, 502, { error: e.message });
  }
}).listen(process.env.PORT || 8787, process.env.HOST || "127.0.0.1", () => console.log("Finder backend running"));
