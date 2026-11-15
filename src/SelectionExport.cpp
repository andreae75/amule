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

#include "SelectionExport.h" // Interface declarations

#include <common/Format.h> // Needed for CFormat

#include <wx/clipbrd.h> // Needed for wxTheClipboard
#include <wx/dataobj.h> // Needed for wxTextDataObject, wxHTMLDataObject

namespace
{

// RFC 4180: quote only when needed, so the common case stays readable.
wxString EscapeCsvField(const wxString &value)
{
	if (value.find_first_of(",\"\r\n") == wxString::npos) {
		return value;
	}
	wxString escaped = value;
	escaped.Replace("\"", "\"\"");
	return "\"" + escaped + "\"";
}

// The contents of a JSON string literal, without the quotes.
wxString EscapeJsonString(const wxString &value)
{
	wxString result;
	result.reserve(value.length());
	for (const wxUniChar c : value) {
		switch (c.GetValue()) {
		case '"':
			result += "\\\"";
			break;
		case '\\':
			result += "\\\\";
			break;
		case '\b':
			result += "\\b";
			break;
		case '\f':
			result += "\\f";
			break;
		case '\n':
			result += "\\n";
			break;
		case '\r':
			result += "\\r";
			break;
		case '\t':
			result += "\\t";
			break;
		default:
			// Below U+0020 there is no short escape and the raw character is illegal. From
			// U+0020 up it goes through as-is: the clipboard gets UTF-8, which JSON allows.
			if (c.GetValue() < 0x20) {
				result += CFormat("\\u%04x") % c.GetValue();
			} else {
				result += c;
			}
		}
	}
	return result;
}

wxString EscapeHtmlText(const wxString &value)
{
	wxString result = value;
	// Ampersand first, or it would escape the escapes.
	result.Replace("&", "&amp;");
	result.Replace("<", "&lt;");
	result.Replace(">", "&gt;");
	result.Replace("\"", "&quot;");
	return result;
}

} // namespace

namespace SelectionExport
{

wxString Render(const Table &table, Format format)
{
	const size_t columns = table.headers.size();
	if (table.rows.empty() || columns == 0) {
		return wxEmptyString;
	}

	wxString out;
	switch (format) {
	case PlainText:
	case CSV: {
		const bool csv = (format == CSV);
		for (size_t i = 0; i < columns; ++i) {
			if (i) {
				out += csv ? "," : "\t";
			}
			out += csv ? EscapeCsvField(table.headers[i]) : table.headers[i];
		}
		out += "\n";
		for (const auto &row : table.rows) {
			for (size_t i = 0; i < columns; ++i) {
				wxString text = i < row.size() ? row[i] : wxString();
				if (i) {
					out += csv ? "," : "\t";
				}
				if (csv) {
					out += EscapeCsvField(text);
				} else {
					// Tab separated, so a tab inside a value would shift every column after it.
					text.Replace("\t", " ");
					out += text;
				}
			}
			out += "\n";
		}
		break;
	}

	case JSON: {
		out += "[\n";
		for (size_t r = 0; r < table.rows.size(); ++r) {
			const auto &row = table.rows[r];
			out += "  {\n";
			for (size_t i = 0; i < columns; ++i) {
				out += "    \"" + EscapeJsonString(table.keys[i]) + "\": \"" +
				       EscapeJsonString(i < row.size() ? row[i] : wxString()) + "\"";
				out += (i + 1 < columns) ? ",\n" : "\n";
			}
			out += "  }";
			out += (r + 1 < table.rows.size()) ? ",\n" : "\n";
		}
		out += "]\n";
		break;
	}

	case HTML: {
		out += "<table border=\"1\" cellspacing=\"0\" cellpadding=\"4\">\n<thead>\n<tr>";
		for (const auto &header : table.headers) {
			out += "<th>" + EscapeHtmlText(header) + "</th>";
		}
		out += "</tr>\n</thead>\n<tbody>\n";
		for (const auto &row : table.rows) {
			out += "<tr>";
			for (size_t i = 0; i < columns; ++i) {
				out += "<td>" + EscapeHtmlText(i < row.size() ? row[i] : wxString()) + "</td>";
			}
			out += "</tr>\n";
		}
		out += "</tbody>\n</table>\n";
		break;
	}
	}
	return out;
}

void CopyToClipboard(const wxString &text, Format format)
{
	if (text.IsEmpty() || !wxTheClipboard->Open()) {
		return;
	}
	wxTheClipboard->UsePrimarySelection(false);
	if (format == HTML) {
		auto *data = new wxDataObjectComposite();
		data->Add(new wxTextDataObject(text), true);
		data->Add(new wxHTMLDataObject(text));
		wxTheClipboard->SetData(data); // takes ownership
	} else {
		wxTheClipboard->SetData(new wxTextDataObject(text));
	}
	wxTheClipboard->Close();
}

wxString KeyFromHeader(const wxString &header, unsigned column)
{
	wxString key;
	bool lastWasSeparator = false;
	for (const wxUniChar c : header) {
		if (wxIsalnum(c)) {
			key += wxTolower(c);
			lastWasSeparator = false;
		} else if (!key.IsEmpty() && !lastWasSeparator) {
			key += "_";
			lastWasSeparator = true;
		}
	}
	while (key.EndsWith("_")) {
		key.RemoveLast();
	}
	return key.IsEmpty() ? wxString(CFormat("column_%u") % column) : key;
}

} // namespace SelectionExport
