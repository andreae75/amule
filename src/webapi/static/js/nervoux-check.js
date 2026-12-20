// NeRvOuX: "Check" in the search results. Asks every server and Kad who has a file right now, since
// the source count of a result may be days old, and shows what they say. A few files at a time:
// the rest wait here, as servers ignore who asks too much.
// The strings are here and not in i18n/*.json, which are upstream's and edited by Weblate.

import { api } from "./api.js";
import { store } from "./store.js";
import { html, useStore } from "./dom.js";
import { getLang, terr } from "./i18n.js";

const KEY = "nervoux:checks"; // hash -> { state: "waiting" | "running" | "done" | "failed", data, error }
const AT_ONCE = 3;
const POLL_MS = 1500;
const MAX_POLLS = 80; // two minutes: Kad takes about 45 seconds

const TEXT = {
  en: {
    column: "Sources now",
    check: "Check",
    check_tip: "Ask the servers and Kad who has this file right now. Nothing is downloaded.",
    check_selected: "Check selected",
    waiting: "Waiting…",
    running: "Asking… {n}",
    reachable: "{n} reachable",
    elsewhere: "{n} on other servers",
    unreachable: "{n} unreachable",
    none: "None",
    failed: "Not checked",
    again: "Click to check again.",
    tip_direct: "Direct: {n}",
    tip_kad: "Through Kad: {n}",
    tip_here: "LowID on this server: {n}",
    tip_else: "LowID on {server}: {n} (usually reachable only from there)",
    tip_low: "LowID on {server}: {n}",
    tip_firewalled: "You have a LowID too: only direct sources can be reached.",
    tip_servers: "Servers: {answered} answered out of {asked}. One with no source may not answer.",
    tip_no_kad: "Kad was not asked: not connected, or already looking for this file.",
  },
  it: {
    column: "Fonti adesso",
    check: "Verifica",
    check_tip: "Chiede ai server e a Kad chi ha questo file in questo momento. Non scarica nulla.",
    check_selected: "Verifica selezionati",
    waiting: "In attesa…",
    running: "Chiedo… {n}",
    reachable: "{n} raggiungibili",
    elsewhere: "{n} su altri server",
    unreachable: "{n} non raggiungibili",
    none: "Nessuna",
    failed: "Non verificato",
    again: "Clicca per verificare di nuovo.",
    tip_direct: "Dirette: {n}",
    tip_kad: "Tramite Kad: {n}",
    tip_here: "ID basso su questo server: {n}",
    tip_else: "ID basso su {server}: {n} (di solito si raggiungono solo da lì)",
    tip_low: "ID basso su {server}: {n}",
    tip_firewalled: "Anche tu hai un ID basso: puoi raggiungere solo le fonti dirette.",
    tip_servers: "Server: {answered} hanno risposto su {asked}. Chi non ha fonti può non rispondere.",
    tip_no_kad: "Kad non interpellato: non collegato, o sta già cercando questo file.",
  },
};

function text(key, params = {}) {
  const s = (TEXT[getLang()] || TEXT.en)[key];
  return Object.entries(params).reduce((out, [k, v]) => out.replaceAll("{" + k + "}", v), s);
}

// Splits what was found by whether it can be reached from here. With a LowID of our own, no other
// LowID can be, on any server, and neither can those Kad would have call us.
export function summarize(data, status) {
  const { ed2k = {}, kad: ownKad = {} } = status || {};
  const on = ed2k.state === "connected";
  const firewalled = on ? !ed2k.high_id : !!ownKad.firewalled_tcp; // as the core decides it
  const here = on ? ed2k.server_ip + ":" + ed2k.server_port : "";
  const low = data.lowid_sources_by_server || [];
  const count = (list) => list.reduce((n, s) => n + s.count, 0);
  const lowHere = firewalled ? 0 : count(low.filter((s) => s.address === here));
  const others = firewalled ? low : low.filter((s) => s.address !== here);
  const kad = data.kad_callback_source_count || 0;
  return {
    firewalled,
    direct: data.direct_source_count || 0,
    kad,
    lowHere,
    others,
    reachable: (data.direct_source_count || 0) + (firewalled ? 0 : kad) + lowHere,
    elsewhere: count(others),
  };
}

const all = () => store.get(KEY) || {};
const put = (hash, entry) => store.set(KEY, { ...all(), [hash]: entry });
const sleep = (ms) => new Promise((done) => setTimeout(done, ms));
const queue = [];
let active = 0;

async function run(hash) {
  const url = "search/results/" + hash + "/sources";
  try {
    put(hash, { state: "running" });
    await api.post(url);
    for (let i = 0; i < MAX_POLLS; i++) {
      await sleep(POLL_MS);
      const data = await api.get(url);
      put(hash, { state: data.running ? "running" : "done", data });
      if (!data.running) return;
    }
    put(hash, { ...all()[hash], state: "done" });
  } catch (e) {
    put(hash, { state: "failed", error: terr(e) });
  }
}

function next() {
  while (active < AT_ONCE && queue.length) {
    active++;
    run(queue.shift()).finally(() => { active--; next(); });
  }
}

export function checkSources(hashes) {
  for (const hash of hashes) {
    const state = (all()[hash] || {}).state;
    if (state === "waiting" || state === "running") continue;
    put(hash, { state: "waiting" });
    queue.push(hash);
  }
  next();
}

function CheckCell({ hash }) {
  const entry = (useStore(KEY) || {})[hash];
  const status = useStore("status");
  const start = () => checkSources([hash]);
  if (!entry) {
    return html`<button class="btn btn-sm admin-only" type="button" title=${text("check_tip")}
                        onClick=${start}>${text("check")}</button>`;
  }
  if (entry.state === "waiting") return html`<span class="check-busy">${text("waiting")}</span>`;
  if (entry.state === "failed") {
    return html`<button class="btn btn-sm admin-only" type="button" title=${entry.error + "\n" + text("again")}
                        onClick=${start}>${text("failed")}</button>`;
  }

  const d = entry.data || {};
  const s = summarize(d, status);
  const found = s.direct + s.kad + s.lowHere + s.elsewhere;
  if (entry.state === "running") {
    return html`<span class="check-busy">${text("running", { n: found || "" })}</span>`;
  }
  const tip = [
    s.direct ? text("tip_direct", { n: s.direct }) : null,
    s.kad ? text("tip_kad", { n: s.kad }) : null,
    s.lowHere ? text("tip_here", { n: s.lowHere }) : null,
    ...s.others.map((o) => text(s.firewalled ? "tip_low" : "tip_else", { server: o.address, n: o.count })),
    s.firewalled && found > s.direct ? text("tip_firewalled") : null,
    d.servers_asked_count ? text("tip_servers", { answered: d.servers_answered_count, asked: d.servers_asked_count }) : null,
    d.kad_asked ? null : text("tip_no_kad"),
    text("again"),
  ].filter(Boolean).join("\n");
  const [kind, label] = s.reachable ? ["good", text("reachable", { n: s.reachable })]
    : s.firewalled && found ? ["some", text("unreachable", { n: found })]
    : s.elsewhere ? ["some", text("elsewhere", { n: s.elsewhere })]
    : ["none", text("none")];
  return html`<button class=${"btn btn-sm check-" + kind} type="button" title=${tip} onClick=${start}>${label}</button>`;
}

// A column for the results table.
export function checkColumn() {
  return {
    key: "nervoux_check", label: text("column"), width: "150px", sortable: true,
    sortVal: (r) => {
      const entry = all()[r.hash];
      if (!entry || !entry.data) return -1;
      const s = summarize(entry.data, store.get("status"));
      return s.reachable * 1000 + s.elsewhere;
    },
    cell: (r) => html`<${CheckCell} hash=${r.hash} />`,
  };
}

export function CheckSelected({ hashes }) {
  return html`<button class="btn btn-sm admin-only" type="button" title=${text("check_tip")}
                      disabled=${!hashes.length} onClick=${() => checkSources(hashes)}>${text("check_selected")}</button>`;
}
