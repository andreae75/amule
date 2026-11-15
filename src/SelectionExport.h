//
// This file is part of the aMule Project.
//
// Copyright (c) 2003-2026 aMule Team ( https://amule-org.github.io )
//
// Any parts of this program derived from the xMule, lMule or eMule project,
// or contributed by third-party developers are copyrighted by their
// respective authors.
//
// This program is free software; you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation; either version 2 of the License, or
// (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with this program; if not, write to the Free Software
// Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA 02111-1307, USA
//

#ifndef SELECTIONEXPORT_H
#define SELECTIONEXPORT_H

// NeRvOuX: "Copy selection to clipboard" for the lists. Kept apart from the list classes so
// the fork's layer on top of upstream's CMuleDataViewCtrl stays a few lines wide.

#include <wx/string.h>

#include <vector>

namespace SelectionExport
{

//! Output formats.
enum Format { PlainText, CSV, JSON, HTML };

//! What a list hands over: one header and one key per column, then the rows.
struct Table
{
	//! Column headers as the user sees them (translated), for text, CSV and HTML.
	std::vector<wxString> headers;
	//! Untranslated JSON keys: a language change must not rename a machine-readable export.
	std::vector<wxString> keys;
	//! Cell texts, one vector per row, in display order.
	std::vector<std::vector<wxString>> rows;
};

//! Renders the table, or returns an empty string if it has no rows.
wxString Render(const Table &table, Format format);

//! Puts rendered text on the clipboard. HTML goes on as markup and as text/html, so a text
//! editor pastes the source and a word processor pastes a table.
void CopyToClipboard(const wxString &text, Format format);

//! A JSON key derived from a header: lower case, runs of other characters become "_".
wxString KeyFromHeader(const wxString &header, unsigned column);

} // namespace SelectionExport

#endif // SELECTIONEXPORT_H
