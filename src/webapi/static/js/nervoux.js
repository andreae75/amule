// NeRvOuX: the fork's name in the web UI, beside the logo and in the window title.
// CMake fills the version in from ClientVersion.h when it installs this file; served straight
// from the source tree, the placeholder stays and only the name is shown.

import { html } from "./dom.js";
import { getLang } from "./i18n.js";

const FILLED_IN = "@AMULE_FORK_VERSION@";
const VERSION = FILLED_IN.startsWith("@") ? "" : " " + FILLED_IN;

document.title = "aMule NeRvOuX Edition" + VERSION;

export function ForkBrand({ login }) {
  return html`
    <span class=${"brand-fork" + (login ? " brand-fork-login" : "")}>
      NeRvOuX<small>${"Edition" + VERSION}</small>
    </span>`;
}

// The About view's fields, from the `fork` object of GET /version.
export function ForkAbout({ fork }) {
  if (!fork) return null;
  const it = getLang() === "it";
  return html`
    <div class="field"><label>${it ? "Edizione" : "Edition"}</label><span>${fork.name + " " + fork.version}</span></div>
    <div class="field"><label>${it ? "Base" : "Based on"}</label><span>${fork.base}</span></div>
    <div class="field">
      <label>${it ? "Sorgenti dell'edizione" : "Source code of this edition"}</label>
      <a href="https://github.com/andreae75/amule" target="_blank" rel="noopener">github.com/andreae75/amule</a>
    </div>`;
}
