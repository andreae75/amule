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
// Foundation, Inc., 51 Franklin St, Fifth Floor, Boston, MA  02110-1301, USA
//

#include "JsonReader.h"


namespace {

//! The null value every failed lookup returns. Const, shared, and never
//! handed out in a form that could be written to.
const CJsonValue& NullValue()
{
	static const CJsonValue s_null;
	return s_null;
}

//! Nesting allowed before a document is called malformed. JSON is
//! recursive and so is the parser, so a file of nothing but open brackets
//! would otherwise run the stack out. Deeper than anything a playlist or
//! a config will ever be, shallow enough to be safe.
const int MAX_DEPTH = 64;

} // namespace


size_t CJsonValue::GetCount() const
{
	switch (m_type) {
		case Array:	return m_array.size();
		case Object:	return m_members.size();
		default:	return 0;
	}
}


const CJsonValue& CJsonValue::At(size_t index) const
{
	if ((m_type != Array) || (index >= m_array.size())) {
		return NullValue();
	}

	return m_array[index];
}


const CJsonValue& CJsonValue::Get(const wxString& key) const
{
	if (m_type != Object) {
		return NullValue();
	}

	for (size_t i = 0; i < m_members.size(); ++i) {
		if (m_members[i].first == key) {
			return m_members[i].second;
		}
	}

	return NullValue();
}


wxString CJsonValue::GetKeyAt(size_t index) const
{
	if ((m_type != Object) || (index >= m_members.size())) {
		return wxEmptyString;
	}

	return m_members[index].first;
}


wxString CJsonValue::GetString(const wxString& defaultValue) const
{
	return (m_type == String) ? m_string : defaultValue;
}


double CJsonValue::GetDouble(double defaultValue) const
{
	return (m_type == Number) ? m_number : defaultValue;
}


long CJsonValue::GetLong(long defaultValue) const
{
	if (m_type != Number) {
		return defaultValue;
	}

	// Rounded rather than truncated: a whole number that survived a trip
	// through a double can come back a hair under itself, and 3.9999 is
	// meant to be 4 rather than 3.
	return static_cast<long>(m_number < 0 ? m_number - 0.5 : m_number + 0.5);
}


bool CJsonValue::GetBool(bool defaultValue) const
{
	return (m_type == Bool) ? m_bool : defaultValue;
}


//! The recursive-descent parser proper. Kept out of the value class so
//! that the scanning state -- one cursor and one error -- is not mixed in
//! with the values it produces.
class CJsonParser
{
public:
	CJsonParser(const wxString& text)
		: m_pos(text.begin()),
		  m_end(text.end()),
		  m_offset(0)
	{}

	bool ParseDocument(CJsonValue& value);

	const wxString& GetError() const	{ return m_error; }

private:
	bool ParseValue(CJsonValue& value, int depth);
	bool ParseObject(CJsonValue& value, int depth);
	bool ParseArray(CJsonValue& value, int depth);
	bool ParseString(wxString& out);
	bool ParseNumber(CJsonValue& value);
	bool ParseLiteral(const wxString& literal);
	bool ParseHex4(unsigned int& out);

	void SkipWhitespace();
	bool AtEnd() const			{ return m_pos == m_end; }
	wxUniChar Peek() const			{ return *m_pos; }
	void Advance()				{ ++m_pos; ++m_offset; }

	bool Fail(const wxString& what);

	wxString::const_iterator m_pos;
	wxString::const_iterator m_end;
	size_t m_offset;
	wxString m_error;
};


bool CJsonParser::Fail(const wxString& what)
{
	if (m_error.IsEmpty()) {
		// Both halves matter when a 2 MB export will not load: what was
		// wrong, and where to look for it.
		m_error = wxString::Format("%s at character %lu",
			what, static_cast<unsigned long>(m_offset));
	}

	return false;
}


void CJsonParser::SkipWhitespace()
{
	while (!AtEnd()) {
		const wxUniChar c = Peek();
		if ((c != ' ') && (c != '\t') && (c != '\n') && (c != '\r')) {
			return;
		}
		Advance();
	}
}


bool CJsonParser::ParseDocument(CJsonValue& value)
{
	SkipWhitespace();
	if (!ParseValue(value, 0)) {
		return false;
	}

	SkipWhitespace();
	if (!AtEnd()) {
		return Fail("trailing content after the end of the document");
	}

	return true;
}


bool CJsonParser::ParseValue(CJsonValue& value, int depth)
{
	if (depth > MAX_DEPTH) {
		return Fail("nested too deeply");
	}

	if (AtEnd()) {
		return Fail("value expected");
	}

	const wxUniChar c = Peek();
	if (c == '{') {
		return ParseObject(value, depth);
	} else if (c == '[') {
		return ParseArray(value, depth);
	} else if (c == '"') {
		wxString text;
		if (!ParseString(text)) {
			return false;
		}
		value.m_type = CJsonValue::String;
		value.m_string = text;
		return true;
	} else if (c == 't') {
		if (!ParseLiteral("true")) {
			return false;
		}
		value.m_type = CJsonValue::Bool;
		value.m_bool = true;
		return true;
	} else if (c == 'f') {
		if (!ParseLiteral("false")) {
			return false;
		}
		value.m_type = CJsonValue::Bool;
		value.m_bool = false;
		return true;
	} else if (c == 'n') {
		if (!ParseLiteral("null")) {
			return false;
		}
		value.m_type = CJsonValue::Null;
		return true;
	}

	return ParseNumber(value);
}


bool CJsonParser::ParseLiteral(const wxString& literal)
{
	for (wxString::const_iterator it = literal.begin(); it != literal.end(); ++it) {
		if (AtEnd() || (Peek() != *it)) {
			return Fail(wxString::Format("'%s' expected", literal));
		}
		Advance();
	}

	return true;
}


bool CJsonParser::ParseObject(CJsonValue& value, int depth)
{
	Advance();	// '{'

	value.m_type = CJsonValue::Object;

	SkipWhitespace();
	if (AtEnd()) {
		return Fail("unterminated object");
	}

	if (Peek() == '}') {
		Advance();
		return true;
	}

	for (;;) {
		SkipWhitespace();
		if (AtEnd() || (Peek() != '"')) {
			return Fail("member name expected");
		}

		wxString key;
		if (!ParseString(key)) {
			return false;
		}

		SkipWhitespace();
		if (AtEnd() || (Peek() != ':')) {
			return Fail("':' expected after a member name");
		}
		Advance();

		SkipWhitespace();
		value.m_members.push_back(CJsonValue::MemberPair(key, CJsonValue()));
		if (!ParseValue(value.m_members.back().second, depth + 1)) {
			return false;
		}

		SkipWhitespace();
		if (AtEnd()) {
			return Fail("unterminated object");
		}

		if (Peek() == ',') {
			Advance();
			continue;
		}

		if (Peek() == '}') {
			Advance();
			return true;
		}

		return Fail("',' or '}' expected in an object");
	}
}


bool CJsonParser::ParseArray(CJsonValue& value, int depth)
{
	Advance();	// '['

	value.m_type = CJsonValue::Array;

	SkipWhitespace();
	if (AtEnd()) {
		return Fail("unterminated array");
	}

	if (Peek() == ']') {
		Advance();
		return true;
	}

	for (;;) {
		SkipWhitespace();
		value.m_array.push_back(CJsonValue());
		if (!ParseValue(value.m_array.back(), depth + 1)) {
			return false;
		}

		SkipWhitespace();
		if (AtEnd()) {
			return Fail("unterminated array");
		}

		if (Peek() == ',') {
			Advance();
			continue;
		}

		if (Peek() == ']') {
			Advance();
			return true;
		}

		return Fail("',' or ']' expected in an array");
	}
}


bool CJsonParser::ParseHex4(unsigned int& out)
{
	out = 0;

	for (int i = 0; i < 4; ++i) {
		if (AtEnd()) {
			return Fail("truncated \\u escape");
		}

		const wxUniChar c = Peek();
		unsigned int digit;
		if ((c >= '0') && (c <= '9')) {
			digit = static_cast<unsigned int>(c.GetValue() - '0');
		} else if ((c >= 'a') && (c <= 'f')) {
			digit = static_cast<unsigned int>(c.GetValue() - 'a') + 10;
		} else if ((c >= 'A') && (c <= 'F')) {
			digit = static_cast<unsigned int>(c.GetValue() - 'A') + 10;
		} else {
			return Fail("\\u needs four hexadecimal digits");
		}

		out = (out << 4) | digit;
		Advance();
	}

	return true;
}


bool CJsonParser::ParseString(wxString& out)
{
	Advance();	// '"'

	out.Clear();

	for (;;) {
		if (AtEnd()) {
			return Fail("unterminated string");
		}

		const wxUniChar c = Peek();
		if (c == '"') {
			Advance();
			return true;
		}

		if (c != '\\') {
			out += c;
			Advance();
			continue;
		}

		Advance();	// '\'
		if (AtEnd()) {
			return Fail("unterminated escape");
		}

		const wxUniChar escape = Peek();
		Advance();

		switch (escape.GetValue()) {
			case '"':	out += '"';	break;
			case '\\':	out += '\\';	break;
			case '/':	out += '/';	break;
			case 'b':	out += '\b';	break;
			case 'f':	out += '\f';	break;
			case 'n':	out += '\n';	break;
			case 'r':	out += '\r';	break;
			case 't':	out += '\t';	break;
			case 'u': {
				unsigned int code = 0;
				if (!ParseHex4(code)) {
					return false;
				}

				// A character outside the basic plane arrives as a
				// surrogate pair, two \u escapes that mean one
				// character. Anything else -- a high surrogate on its
				// own, a low one first -- is passed through as it
				// came: this reads files, it does not grade them.
				if ((code >= 0xD800) && (code <= 0xDBFF)
						&& !AtEnd() && (Peek() == '\\')) {
					wxString::const_iterator next = m_pos;
					++next;
					if ((next != m_end) && (*next == 'u')) {
						const wxString::const_iterator save = m_pos;
						const size_t saveOffset = m_offset;
						Advance();	// '\'
						Advance();	// 'u'

						unsigned int low = 0;
						if (!ParseHex4(low)) {
							return false;
						}

						if ((low >= 0xDC00) && (low <= 0xDFFF)) {
							code = 0x10000
								+ ((code - 0xD800) << 10)
								+ (low - 0xDC00);
						} else {
							// Not a pair after all: put the second
							// escape back for the loop to handle.
							m_pos = save;
							m_offset = saveOffset;
						}
					}
				}

				out += wxUniChar(code);
				break;
			}
			default:
				return Fail("unknown escape sequence");
		}
	}
}


bool CJsonParser::ParseNumber(CJsonValue& value)
{
	const wxString::const_iterator start = m_pos;
	const size_t startOffset = m_offset;

	if (!AtEnd() && (Peek() == '-')) {
		Advance();
	}

	bool anyDigits = false;
	while (!AtEnd() && (Peek() >= '0') && (Peek() <= '9')) {
		anyDigits = true;
		Advance();
	}

	if (!AtEnd() && (Peek() == '.')) {
		Advance();
		while (!AtEnd() && (Peek() >= '0') && (Peek() <= '9')) {
			anyDigits = true;
			Advance();
		}
	}

	if (!anyDigits) {
		m_pos = start;
		m_offset = startOffset;
		return Fail("value expected");
	}

	if (!AtEnd() && ((Peek() == 'e') || (Peek() == 'E'))) {
		Advance();
		if (!AtEnd() && ((Peek() == '+') || (Peek() == '-'))) {
			Advance();
		}

		bool anyExponent = false;
		while (!AtEnd() && (Peek() >= '0') && (Peek() <= '9')) {
			anyExponent = true;
			Advance();
		}

		if (!anyExponent) {
			return Fail("exponent expected");
		}
	}

	// Converted from the text rather than accumulated digit by digit, so
	// that the rounding is the C library's and not ours.
	const wxString text(start, m_pos);
	double parsed = 0.0;
	if (!text.ToCDouble(&parsed)) {
		return Fail("number out of range");
	}

	value.m_type = CJsonValue::Number;
	value.m_number = parsed;

	return true;
}


bool CJsonValue::Parse(const wxString& text, wxString* error)
{
	*this = CJsonValue();

	CJsonParser parser(text);
	if (!parser.ParseDocument(*this)) {
		if (error != NULL) {
			*error = parser.GetError();
		}
		*this = CJsonValue();
		return false;
	}

	return true;
}
// File_checked_for_headers
