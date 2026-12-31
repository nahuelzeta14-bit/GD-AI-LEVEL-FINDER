const MODEL = process.env.AI_MODEL || "claude-haiku-5-5";

export async function askJSON(system, payload) {
  const res = await fetch("https://api.anthropic.com/v1/messages", {
    method: "POST",
    headers: {
      "content-type": "application/json",
      "x-api-key": process.env.ANTHROPIC_API_KEY,
      "anthropic-version": "2023-06-01",
    },
    body: JSON.stringify({
      model: MODEL,
      max_tokens: 4000,
      system: system + " Reply with one JSON object and nothing else.",
      messages: [{ role: "user", content: JSON.stringify(payload) }],
    }),
    signal: AbortSignal.timeout(60_000),
  });
  if (!res.ok) throw new Error(`AI API returned HTTP ${res.status}`);
  const json = await res.json();
  const text = (json.content ?? []).map((b) => b.text ?? "").join("");
  try {
    return JSON.parse(text.slice(text.indexOf("{"), text.lastIndexOf("}") + 1));
  } catch {
    throw new Error("The AI reply was not valid JSON");
  }
}
