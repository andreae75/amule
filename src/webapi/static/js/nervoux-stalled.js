// NeRvOuX: "Why is it stuck?" in the download detail. Says why a download is not moving and, when
// its sources have a LowID on another server, offers to connect there.
// The strings are here and not in i18n/*.json, which are upstream's and edited by Weblate.

import { api } from "./api.js";
import { html, useState, useEffect, useStore } from "./dom.js";
import { toast } from "./components.js";
import { getLang, t, terr } from "./i18n.js";

const TEXT = {
  en: {
    title: "Why is it stuck?",
    disk: "There is not enough disk space.",
    offline: "aMule is not connected to eD2k or Kad, so it cannot look for sources.",
    queued_at: "In the queue of sources: {n}. Best place: {place}. It starts by itself when its turn comes.",
    queued: "In the queue of sources: {n}. It starts by itself when its turn comes.",
    no_parts: "Sources that do not have the parts you are missing: {n}.",
    unreached: "Sources not reached yet: {n}.",
    none: "No source found: nobody online seems to have this file right now.",
    lowid: "LowID sources on {server}: {n}. They can usually be reached only from that server.",
    own_lowid: "aMule has a LowID too, so it cannot reach LowID sources even from their server: check that its TCP port is open.",
    connect: "Connect to that server",
  },
  it: {
    title: "Perché è fermo?",
    disk: "Non c'è abbastanza spazio su disco.",
    offline: "aMule non è collegato né a eD2k né a Kad, quindi non può cercare fonti.",
    queued_at: "In coda da fonti: {n}. Posto migliore: {place}. Parte da solo quando arriva il turno.",
    queued: "In coda da fonti: {n}. Parte da solo quando arriva il turno.",
    no_parts: "Fonti che non hanno le parti che ti mancano: {n}.",
    unreached: "Fonti non ancora raggiunte: {n}.",
    none: "Nessuna fonte trovata: al momento nessuno in rete sembra avere questo file.",
    lowid: "Fonti con ID basso su {server}: {n}. Di solito si raggiungono solo da quel server.",
    own_lowid: "Anche aMule ha un ID basso, quindi non può raggiungere le fonti con ID basso nemmeno dal loro server: controlla che la sua porta TCP sia aperta.",
    connect: "Collegati a quel server",
  },
};

function text(key, params = {}) {
  const s = (TEXT[getLang()] || TEXT.en)[key];
  return Object.entries(params).reduce((out, [k, v]) => out.replaceAll("{" + k + "}", v), s);
}

// What the sources of a download are doing, as [text key, params] lines. `clients` is null until
// loaded; the total is the download's own, so a source not listed yet counts as not reached.
export function sourceLines(total, clients) {
  const mine = (clients || []).filter((c) => !c.a4af);
  const queued = mine.filter((c) => c.download_state === "queued");
  const noParts = mine.filter((c) => c.download_state === "no_needed_parts").length;
  const places = queued.map((c) => c.remote_queue_position).filter((p) => p > 0);
  const rest = total - queued.length - noParts;
  const lines = [];
  if (places.length) lines.push(["queued_at", { n: queued.length, place: Math.min(...places) }]);
  else if (queued.length) lines.push(["queued", { n: queued.length }]);
  if (noParts) lines.push(["no_parts", { n: noParts }]);
  if (clients && rest > 0) lines.push(["unreached", { n: rest }]);
  return lines;
}

// What to show for download `d`, or null when it is moving or not meant to.
export function stallReasons(d, status, clients) {
  if (d.status === "insufficient_disk") return { lines: [["disk"]], servers: [] };
  if (d.status !== "downloading") return null;
  const src = d.sources || {};
  if (src.transferring > 0 || d.speed_bytes_per_second > 0) return null;

  const ed2k = (status && status.ed2k) || {};
  const kad = (status && status.kad) || {};
  const onEd2k = ed2k.state === "connected";
  if (status && !onEd2k && kad.state !== "connected") return { lines: [["offline"]], servers: [] };

  // Those of the server we are on are asked for a callback like any other source.
  const here = onEd2k ? ed2k.server_ip + ":" + ed2k.server_port : "";
  const servers = (d.lowid_sources_by_server || [])
    .filter((s) => s.address !== here)
    .sort((a, b) => b.count - a.count);
  const lines = src.total > 0 ? sourceLines(src.total, clients) : servers.length ? [] : [["none"]];
  const ownLowId = onEd2k && !ed2k.high_id;
  if (servers.length && ownLowId) lines.push(["own_lowid"]);
  return { lines, servers, canConnect: !ownLowId };
}

export function WhyStalled({ d }) {
  const status = useStore("status");
  const [known, setKnown] = useState([]);
  const [busy, setBusy] = useState(false);
  const [clients, setClients] = useState(null);
  const why = stallReasons(d, status, clients);
  const total = why ? (d.sources || {}).total || 0 : 0;

  // The place in a queue moves without any event for the file, hence the timer.
  useEffect(() => {
    setClients(null);
    if (!total) return undefined;
    let alive = true;
    const load = () => api.get("downloads/" + d.hash + "/clients")
      .then((r) => { if (alive) setClients(r.clients || []); }).catch(() => {});
    load();
    const timer = setInterval(load, 15000);
    return () => { alive = false; clearInterval(timer); };
  }, [d.hash, total]);
  const addresses = why ? why.servers.map((s) => s.address).join() : "";

  // Only for the names, and to offer no button for a server no longer in the list.
  useEffect(() => {
    if (!addresses) return undefined;
    let alive = true;
    api.list("servers").then((r) => { if (alive) setKnown(r.servers || []); }).catch(() => {});
    return () => { alive = false; };
  }, [addresses]);

  if (!why) return null;

  const connect = async (address) => {
    setBusy(true);
    try {
      // As it is: the API does not decode a "%3A" here.
      await api.post("servers/by-address/" + address + "/connect");
      toast(t("networks_server_toast_connecting"), "success");
    } catch (e) {
      toast(terr(e) || t("networks_server_error"), "error");
    }
    setBusy(false);
  };

  return html`
    <div class="why-stalled">
      <h5 class="detail-group-title">${text("title")}</h5>
      ${why.lines.map(([key, params]) => html`<p key=${key}>${text(key, params)}</p>`)}
      ${why.servers.map((s) => {
        const server = known.find((k) => k.address === s.address);
        return html`
          <p key=${s.address}>
            ${text("lowid", { server: (server && server.name) || s.address, n: s.count })}
            ${server && why.canConnect ? html`
              <button class="btn btn-sm admin-only" type="button" title=${s.address} disabled=${busy}
                      onClick=${() => connect(s.address)}>${text("connect")}</button>` : null}
          </p>`;
      })}
    </div>`;
}
