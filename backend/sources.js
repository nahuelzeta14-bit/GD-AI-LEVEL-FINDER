// Only source of level IDs. Field names checked against AREDL's backend source
// and the GDDL Geode mod (API v4).
const AREDL = "https://api.aredl.net/v2/api/aredl";
const GDDL = "https://gdladder.com/api";
const cache = new Map();

async function getJSON(url) {
  const hit = cache.get(url);
  if (hit && Date.now() - hit.at < 15 * 60_000) return hit.data;
  const res = await fetch(url, {
    headers: { "User-Agent": "gd-ai-level-finder/0.1" },
    signal: AbortSignal.timeout(20_000),
  });
  if (!res.ok) throw new Error(`${new URL(url).host} returned HTTP ${res.status}`);
  const data = await res.json();
  if (cache.size > 500) cache.clear();
  cache.set(url, { at: Date.now(), data });
  return data;
}

export async function aredlLevels() {
  const [levels, tags] = await Promise.all([getJSON(`${AREDL}/levels`), getJSON(`${AREDL}/tags`)]);
  if (!Array.isArray(levels) || !Array.isArray(tags)) throw new Error("Unexpected AREDL response");
  const names = new Map(tags.map((t) => [t.id, t.name]));
  return levels
    .filter((l) => l.level_id > 0 && !l.two_player)
    .map((l) => ({
      id: l.level_id,
      name: l.name,
      tags: (l.tags ?? []).map((t) => names.get(t)).filter(Boolean),
      tier: l.gddl_tier ?? null,
      enjoyment: l.edel_enjoyment ?? null,
      position: l.position ?? null,
      source: "AREDL",
    }));
}

export async function gddlLevels(params) {
  const query = new URLSearchParams({ page: "0", limit: "25", ...params });
  const json = await getJSON(`${GDDL}/levels?${query}`);
  if (!Array.isArray(json?.data)) throw new Error("Unexpected GDDL response");
  return json.data
    .filter((l) => (l.levelId ?? l.id) > 3)
    .map((l) => ({
      id: l.levelId ?? l.id,
      name: l.name ?? l.Meta?.name ?? null,
      tags: [],
      tier: l.rating ?? null,
      enjoyment: l.enjoyment ?? null,
      source: "GDDL",
    }));
}
