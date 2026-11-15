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

#include "Playlist.h"

#include <common/JsonReader.h>
#include <common/MediaFormats.h>
#include <common/Path.h>

#include <wx/ffile.h>
#include <wx/translation.h>


namespace {

//! Words that describe the release rather than the music. They turn up on
//! one side of a comparison and not on the other -- a playlist says
//! "(feat. Crystal Waters) [Radio Edit]" where a shared file says nothing
//! at all -- so requiring them would reject the right file.
const wxChar* const s_noiseWords[] = {
	wxT("audio"),
	wxT("edit"),
	wxT("feat"),
	wxT("featuring"),
	wxT("flac"),
	wxT("ft"),
	wxT("hd"),
	wxT("hq"),
	wxT("official"),
	wxT("radio"),
	wxT("remaster"),
	wxT("remastered"),
	wxT("version"),
	wxT("video"),
	wxT("www")
};


bool IsNoiseWord(const wxString& word)
{
	for (size_t i = 0; i < WXSIZEOF(s_noiseWords); ++i) {
		if (word == s_noiseWords[i]) {
			return true;
		}
	}

	return false;
}


//! Below this, a file cannot be lossless whatever its extension says: it
//! is 320 kbit/s, which is where the best lossy encodings sit.
const double MIN_LOSSLESS_BYTES_PER_SECOND = 40000.0;

//! Above this, a FLAC is not one track. 24 bit / 96 kHz stereo runs to
//! about 3.5 Mbit/s, so anything much larger for the running time is an
//! album, a concert or a disc image that happens to mention the track.
const double MAX_LOSSLESS_BYTES_PER_SECOND = 450000.0;

//! DSD is in another league -- DSD128 stereo is around 1.4 MB/s -- so the
//! same ceiling would throw away every one of them.
const double MAX_DSD_BYTES_PER_SECOND = 1600000.0;


//! The first value present among several spellings of the same field. An
//! export is someone else's format: "duration_ms" today, "durationMs" in
//! the next version of their script.
const CJsonValue& FirstOf(const CJsonValue& object,
	const wxChar* a, const wxChar* b = NULL, const wxChar* c = NULL)
{
	const CJsonValue& first = object.Get(a);
	if (!first.IsNull()) {
		return first;
	}

	if (b != NULL) {
		const CJsonValue& second = object.Get(b);
		if (!second.IsNull()) {
			return second;
		}
	}

	if (c != NULL) {
		return object.Get(c);
	}

	return first;
}


//! The array of tracks, wherever the export chose to put it.
const CJsonValue& FindTracks(const CJsonValue& root)
{
	if (root.IsArray()) {
		return root;
	}

	const CJsonValue& nested = root.Get("playlist").Get("tracks");
	if (nested.IsArray()) {
		return nested;
	}

	return root.Get("tracks");
}

} // namespace


wxArrayString TokensForMatch(const wxString& text)
{
	wxArrayString tokens;

	wxString word;
	// One pass, splitting on anything that is not a letter or a digit:
	// spaces, underscores, dots, brackets and dashes all separate words in
	// one name or another, and telling them apart buys nothing.
	for (wxString::const_iterator it = text.begin(); it != text.end(); ++it) {
		const wxUniChar c = *it;
		if (wxIsalnum(c)) {
			word += wxTolower(c);
			continue;
		}

		if (!word.IsEmpty()) {
			if (!IsNoiseWord(word)) {
				tokens.Add(word);
			}
			word.Clear();
		}
	}

	if (!word.IsEmpty() && !IsNoiseWord(word)) {
		tokens.Add(word);
	}

	return tokens;
}


wxString CoreTitle(const wxString& title)
{
	wxString core;

	int depth = 0;
	for (wxString::const_iterator it = title.begin(); it != title.end(); ++it) {
		const wxUniChar c = *it;
		if ((c == '(') || (c == '[') || (c == '{')) {
			++depth;
		} else if ((c == ')') || (c == ']') || (c == '}')) {
			if (depth > 0) {
				--depth;
			}
		} else if (depth == 0) {
			core += c;
		}
	}

	core.Trim().Trim(false);

	// A title that is nothing but a bracket -- "(I Can't Get No)
	// Satisfaction" shorn of its front half would be empty -- keeps all
	// of itself rather than none.
	return TokensForMatch(core).IsEmpty() ? title : core;
}


wxString SearchKeywordsFor(const CPlaylistTrack& track)
{
	// Artist first, title second, both stripped of the noise: the network
	// ANDs the words, so every one that the file might not carry is a way
	// of finding nothing.
	wxString keywords;

	const wxArrayString artist = TokensForMatch(track.artist);
	for (size_t i = 0; i < artist.GetCount(); ++i) {
		keywords += artist[i] + " ";
	}

	// Only the core of the title: every extra word is one more thing the
	// file has to be called, and the network ANDs them all.
	const wxArrayString title = TokensForMatch(CoreTitle(track.title));
	for (size_t i = 0; i < title.GetCount(); ++i) {
		keywords += title[i] + " ";
	}

	keywords.Trim();

	return keywords;
}


int ScorePlaylistCandidate(const CPlaylistTrack& track,
	const CPath& fileName, uint64 fileSize, uint32 sourceCount)
{
	if (!IsHDAudioFileName(fileName)) {
		return -1;
	}

	const wxArrayString titleTokens = TokensForMatch(CoreTitle(track.title));
	if (titleTokens.IsEmpty()) {
		return -1;
	}

	const wxArrayString fileTokens = TokensForMatch(fileName.GetPrintable());

	// The whole core title has to be in the name. Half a title matches
	// half the network.
	for (size_t i = 0; i < titleTokens.GetCount(); ++i) {
		if (fileTokens.Index(titleTokens[i]) == wxNOT_FOUND) {
			return -1;
		}
	}

	// What was in brackets is not required, but a file that says it too is
	// more likely to be the same recording: the remix and the radio edit
	// are different files with the same core title.
	const wxArrayString fullTokens = TokensForMatch(track.title);
	size_t detailHits = 0;
	for (size_t i = 0; i < fullTokens.GetCount(); ++i) {
		if ((titleTokens.Index(fullTokens[i]) == wxNOT_FOUND)
				&& (fileTokens.Index(fullTokens[i]) != wxNOT_FOUND)) {
			++detailHits;
		}
	}

	const wxArrayString artistTokens = TokensForMatch(track.artist);
	size_t artistHits = 0;
	for (size_t i = 0; i < artistTokens.GetCount(); ++i) {
		if (fileTokens.Index(artistTokens[i]) != wxNOT_FOUND) {
			++artistHits;
		}
	}

	// A one-word title like "Ride" or "BOOM" is a word, not an
	// identifier: on its own it matches half the music ever shared. Such a
	// title only counts when the artist is there to anchor it.
	const bool titleIsWeak = (titleTokens.GetCount() == 1)
		&& (titleTokens[0].length() < 6);
	if (titleIsWeak && (artistHits == 0)) {
		return -1;
	}

	if (track.durationMs > 0) {
		const double seconds = track.durationMs / 1000.0;
		const double perSecond = fileSize / seconds;
		const double ceiling = IsDSDFileName(fileName)
			? MAX_DSD_BYTES_PER_SECOND : MAX_LOSSLESS_BYTES_PER_SECOND;

		if ((perSecond < MIN_LOSSLESS_BYTES_PER_SECOND) || (perSecond > ceiling)) {
			return -1;
		}
	}

	// Everything that gets this far is plausible; what is left is to rank
	// them. The artist counts for more than the crowd -- a file the right
	// artist's name is on beats a better-seeded file that only shares the
	// title -- but among equals the crowd decides, because a file with two
	// sources is a download that never finishes.
	int score = 100;
	if (!artistTokens.IsEmpty()) {
		score += static_cast<int>((200 * artistHits) / artistTokens.GetCount());
	}

	score += static_cast<int>(detailHits > 4 ? 40 : detailHits * 10);
	score += static_cast<int>(sourceCount > 100 ? 100 : sourceCount);

	return score;
}


bool CPlaylist::LoadFromText(const wxString& text, wxString* error)
{
	m_name.Clear();
	m_tracks.clear();

	CJsonValue root;
	if (!root.Parse(text, error)) {
		return false;
	}

	m_name = root.Get("playlist").Get("name").GetString();
	if (m_name.IsEmpty()) {
		m_name = root.Get("name").GetString();
	}

	const CJsonValue& tracks = FindTracks(root);
	if (!tracks.IsArray()) {
		if (error != NULL) {
			*error = _("No list of tracks was found in this file.");
		}
		return false;
	}

	for (size_t i = 0; i < tracks.GetCount(); ++i) {
		const CJsonValue& entry = tracks.At(i);

		CPlaylistTrack track;
		track.title = FirstOf(entry, wxT("title"), wxT("name")).GetString();
		if (track.title.IsEmpty()) {
			// Nothing to search for: a separator, a heading, a track the
			// export could not name. Skipped rather than fatal.
			continue;
		}

		track.artist = FirstOf(entry, wxT("artist"), wxT("artistName"),
			wxT("albumArtist")).GetString();
		track.album = FirstOf(entry, wxT("album"), wxT("albumName")).GetString();

		const long duration = FirstOf(entry, wxT("duration_ms"),
			wxT("durationMs"), wxT("durationInMillis")).GetLong();
		track.durationMs = (duration > 0) ? static_cast<uint32>(duration) : 0;

		m_tracks.push_back(track);
	}

	if (m_tracks.empty()) {
		if (error != NULL) {
			*error = _("This playlist holds no track with a title.");
		}
		return false;
	}

	return true;
}


bool CPlaylist::LoadFromFile(const CPath& path, wxString* error)
{
	m_name.Clear();
	m_tracks.clear();

	wxFFile file(path.GetRaw(), wxT("rb"));
	if (!file.IsOpened()) {
		if (error != NULL) {
			*error = _("The file could not be opened.");
		}
		return false;
	}

	wxString text;
	if (!file.ReadAll(&text, wxConvUTF8)) {
		if (error != NULL) {
			*error = _("The file could not be read as UTF-8 text.");
		}
		return false;
	}

	// A byte order mark is legal in a file and illegal in the grammar, and
	// exporters emit one often enough that refusing it would look like a
	// bug in us.
	if (!text.IsEmpty() && (text[0] == wxUniChar(0xFEFF))) {
		text = text.Mid(1);
	}

	if (!LoadFromText(text, error)) {
		return false;
	}

	if (m_name.IsEmpty()) {
		m_name = path.GetFullName().RemoveExt().GetPrintable();
	}

	return true;
}
// File_checked_for_headers
