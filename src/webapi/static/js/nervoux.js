// NeRvOuX: the fork's name in the web UI, beside the logo and in the window title.
// CMake fills the version in from ClientVersion.h when it installs this file; served straight
// from the source tree, the placeholder stays and only the name is shown.

import { html } from "./dom.js";

const FILLED_IN = "@AMULE_FORK_VERSION@";
const VERSION = FILLED_IN.startsWith("@") ? "" : " " + FILLED_IN;

document.title = "aMule NeRvOuX Edition" + VERSION;

export function ForkBrand({ login }) {
  return html`
    <span class=${"brand-fork" + (login ? " brand-fork-login" : "")}>
      NeRvOuX<small>${"Edition" + VERSION}</small>
    </span>`;
}
