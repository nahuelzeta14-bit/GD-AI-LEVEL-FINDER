import { aredlLevels, gddlLevels } from "./sources.js";
import { askJSON } from "./ai.js";
import { localIntent, localRank } from "./local.js";

const DIFFICULTIES = ["easy", "medium", "hard", "insane", "extreme"];
const MODES = ["wave", "ship", "cube", "ufo", "robot", "spider", "swing"];
const norm = (s) => String(s ?? "").toLowerCase().trim();

async function findReference(extreme, id, name) {
  const hit = extreme.find((l) => (id ? l.id === id : norm(l.name) === norm(name)));
  if (hit) return hit;
  if (id) return { id, name: null, tags: [], tier: (await gddlTier(id)) };
  const found = await gddlLevels({ name });
  return found.find((l) => norm(l.name) === norm(name)) ?? found[0] ?? null;
}

async function gddlTier(id) {
  const found = await gddlLevels({ minID: String(id), maxID: String(id) }).catch(() => []);
  return found[0]?.tier ?? null;
}

// Higher is closer. Shared tags count most, then nearby GDDL tier.
function score(level, wanted, ref, underrated) {
  let s = wanted.filter((t) => level.tags.some((x) => norm(x) === norm(t))).length * 3;
  if (ref) {
    s += level.tags.filter((t) => ref.tags.includes(t)).length * 2;
    if (ref.tier && level.tier) s -= Math.abs(ref.tier - level.tier);
  }
  if (underrated) s += (level.enjoyment ?? 0) / 100 + (level.position ?? 0) / 500;
  return s;
}

export async function search(input) {
  const notes = [];
  const extreme = await aredlLevels().catch((e) => (notes.push(e.message), []));
  const tagNames = [...new Set(extreme.flatMap((l) => l.tags))];

  const useAI = Boolean(process.env.ANTHROPIC_API_KEY);
  if (!useAI) notes.push("Free mode: keyword matching, no AI.");

  const intent = !useAI ? localIntent({ request: input.query, availableTags: tagNames }) : await askJSON(
    "You interpret Geometry Dash level search requests. Return {difficulty: easy|medium|hard|insane|extreme|null, " +
      "gamemodes: string[], tags: string[] (only from availableTags), similarTo: level name or null, underrated: boolean}.",
    { request: input.query, availableTags: tagNames }
  );

  let difficulty = norm(input.difficulty) || norm(intent.difficulty);
  const mode = norm(input.gamemode);
  const modes = mode ? [mode] : (intent.gamemodes ?? []).map(norm).filter((m) => MODES.includes(m));
  const underrated = input.underrated || intent.underrated === true;

  let ref = null;
  if (input.similarTo || intent.similarTo) {
    ref = await findReference(extreme, input.similarTo, intent.similarTo);
    if (!ref) return { results: [], note: "Reference level not found" };
    if (!difficulty && ref.source === "AREDL") difficulty = "extreme";
    if (!difficulty && ref.tier) difficulty = DIFFICULTIES[Math.min(4, Math.floor((ref.tier - 0.5) / 5))] ?? "";
  }

  const wanted = [...modes, ...(intent.tags ?? [])];
  const useAredl = difficulty === "extreme" || (!difficulty && wanted.length > 0);
  let pool;
  if (useAredl) {
    pool = extreme;
  } else {
    const params = { sort: "enjoyment", sortDirection: "desc", minEnjoymentCount: "5" };
    if (difficulty) params.difficulty = difficulty;
    if (underrated) params.maxSubmissionCount = "40";
    pool = await gddlLevels(params);
  }

  // A gamemode button is a hard filter, so it needs real tag data.
  if (mode) {
    pool = pool.filter((l) => l.tags.some((t) => norm(t) === mode));
    if (!pool.length)
      return { results: [], note: `No verified ${mode} tags here. Gamemode tags only cover Extreme Demons (AREDL).` };
  }

  const candidates = pool
    .filter((l) => l.id !== ref?.id)
    .map((l) => [score(l, wanted, ref, underrated), l])
    .sort((a, b) => b[0] - a[0])
    .slice(0, 60)
    .map(([, l]) => l);
  if (!candidates.length) return { results: [], note: notes.join(" ") || "No matching levels" };

  const ranked = !useAI ? localRank({ wanted, reference: ref, candidates }) : await askJSON(
    "Rank the best 8 candidates for the request. Use ONLY candidate ids. Return {results:[{id, reason, gameplay, " +
      "decoration}]}. Plain English ASCII, each under 90 characters. Base gameplay on the given tags. If you rely " +
      "on your own knowledge of a level, start that field with 'AI estimate:'. If you don't know, write 'Unknown'. " +
      "Never claim a match the data does not support.",
    { request: input.query, wanted, reference: ref, candidates }
  );

  const byId = new Map(candidates.map((l) => [l.id, l]));
  const results = [];
  for (const r of ranked.results ?? []) {
    const level = byId.get(Number(r.id));
    if (!level) continue; // invented or repeated ID
    byId.delete(level.id);
    const tags = level.tags.join(", ");
    results.push({
      id: level.id,
      reason: String(r.reason ?? "").slice(0, 120),
      gameplay: tags || String(r.gameplay ?? "Unknown").slice(0, 100),
      decoration: String(r.decoration ?? "Unknown").slice(0, 100),
      source: `${level.source}${level.tier ? `, GDDL tier ${Math.round(level.tier)}` : ""}`,
    });
    if (results.length === 8) break;
  }
  if (!useAredl && wanted.length)
    notes.push("Gameplay style is not tag-verified below Extreme.");
  return { results, note: notes.join(" ") };
}
