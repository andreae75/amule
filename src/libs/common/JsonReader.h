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

#ifndef JSONREADER_H
#define JSONREADER_H

#include <wx/string.h>

#include <utility>
#include <vector>


/**
 * One JSON value: null, a bool, a number, a string, an array or an object.
 *
 * A reader, not a writer. It exists because the playlist importer has to
 * read a file some other program wrote, and there is nothing in wx or in
 * the tree that can do it -- what little JSON aMule produces it produces
 * by hand, and the one place that reads any (the version check) gets away
 * with a regular expression over a reply of known shape.
 *
 * Reading is different: a hand-written scan of someone else's file is how
 * you end up mistaking an escaped quote for the end of a string. So the
 * grammar is parsed properly, once, here -- with the escapes, the
 * surrogate pairs and the number formats that RFC 8259 asks for -- and the
 * callers deal in values.
 *
 * Access never throws and never fails: asking an object for a key it does
 * not have, or an array for an index out of range, gives the null value
 * back, and asking a value for a type it does not have gives the default.
 * A caller can therefore walk the shape it expects and check for emptiness
 * at the end, instead of testing every step.
 */
class CJsonValue
{
public:
	enum EType {
		Null,
		Bool,
		Number,
		String,
		Array,
		Object
	};

	CJsonValue() : m_type(Null), m_bool(false), m_number(0.0) {}

	EType GetType() const		{ return m_type; }
	bool IsNull() const		{ return m_type == Null; }
	bool IsArray() const		{ return m_type == Array; }
	bool IsObject() const		{ return m_type == Object; }

	/** Number of array elements, or of object members; zero for the rest. */
	size_t GetCount() const;

	/** Array element by index, the null value if there is none. */
	const CJsonValue& At(size_t index) const;

	/** Object member by name, the null value if there is none. */
	const CJsonValue& Get(const wxString& key) const;

	/** The name of the index'th member, empty if this is not an object. */
	wxString GetKeyAt(size_t index) const;

	wxString GetString(const wxString& defaultValue = wxEmptyString) const;
	double GetDouble(double defaultValue = 0.0) const;
	long GetLong(long defaultValue = 0) const;
	bool GetBool(bool defaultValue = false) const;

	/**
	 * Parses a complete JSON document.
	 *
	 * @param text The document.
	 * @param error Set to a message with a character offset on failure.
	 * @return true if the whole text was one well-formed value.
	 */
	bool Parse(const wxString& text, wxString* error = NULL);

private:
	typedef std::pair<wxString, CJsonValue> MemberPair;

	EType m_type;
	bool m_bool;
	double m_number;
	wxString m_string;
	std::vector<CJsonValue> m_array;
	std::vector<MemberPair> m_members;

	friend class CJsonParser;
};

#endif // JSONREADER_H
// File_checked_for_headers
