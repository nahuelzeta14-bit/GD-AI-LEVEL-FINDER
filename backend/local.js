// Free mode: keyword matching instead of AI. English requests only.
export function localIntent({ request, availableTags }) {
  const q = request.toLowerCase();
  const has = (word) => new RegExp(`\\b${word.toLowerCase().replace(/[.*+?^${}()|[\]\\]/g, "\\$&")}s?\\b`).test(q);
  return {
    difficulty: ["easy", "medium", "hard", "insane", "extreme"].find((d) => has(`${d} demon`)) ?? null,
    gamemodes: ["wave", "ship", "cube", "ufo", "robot", "spider", "swing"].filter(has),
    tags: availableTags.filter(has),
    similarTo: q.match(/(?:similar to|levels like)\s+(.+?)[.!?]*$/)?.[1] ?? null,
    underrated: has("underrated"),
  };
}

export function localRank({ wanted, reference, candidates }) {
  return {
    results: candidates.slice(0, 8).map((l) => {
      const shared = l.tags.filter((t) =>
        reference?.tags.includes(t) || wanted.some((w) => w.toLowerCase() === t.toLowerCase()));
      return {
        id: l.id,
        reason: shared.length ? `Matching tags: ${shared.join(", ")}`
          : reference ? "Close in difficulty to the reference" : "Matches the difficulty search",
        gameplay: "Unknown",
        decoration: "Unknown",
      };
    }),
  };
}
