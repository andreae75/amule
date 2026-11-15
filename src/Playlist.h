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

#ifndef PLAYLIST_H
#define PLAYLIST_H

#include "Types.h"

#include <wx/arrstr.h>
#include <wx/string.h>

#include <vector>

class CPath;


/** One track of a playlist, as much of it as is any use for searching. */
struct CPlaylistTrack
{
	CPlaylistTrack() : durationMs(0) {}

	wxString title;
	wxString artist;
	wxString album;
	//! Playing time in milliseconds, zero when the export did not say.
	uint32 durationMs;
};


/**
 * A playlist read from a file some other program wrote.
 *
 * The shape it expects is the one Apple Music exports through the user's
 * own script -- an object with a "playlist" holding "tracks" -- but it is
 * deliberately forgiving about the wrapping and about the spelling of the
 * keys, because the file comes from outside and there is no reason to make
 * a person edit an export to satisfy us. Anything with a title is a track;
 * everything else about it is optional.
 */
class CPlaylist
{
public:
	CPlaylist() {}

	/**
	 * Reads and parses a playlist.
	 *
	 * @param path The file to read.
	 * @param error Set to a message the user can act on when this fails.
	 * @return true if the file parsed and held at least one track.
	 */
	bool LoadFromFile(const CPath& path, wxString* error = NULL);

	/** As LoadFromFile(), on a document already in memory. */
	bool LoadFromText(const wxString& text, wxString* error = NULL);

	const wxString& GetName() const			{ return m_name; }
	size_t GetTrackCount() const			{ return m_tracks.size(); }
	const CPlaylistTrack& GetTrack(size_t i) const	{ return m_tracks[i]; }

private:
	wxString m_name;
	std::vector<CPlaylistTrack> m_tracks;
};


/**
 * The pieces of a name that are worth comparing.
 *
 * Lower-cased, punctuation turned into gaps, and the words that say
 * something about the release rather than about the music thrown away --
 * "feat", "radio edit", "remastered" and friends. A track called
 * "Destination Calabria (feat. Crystal Waters) [Radio Edit]" and a file
 * called "Alex_Gaudino_-_Destination_Calabria.flac" have to end up with
 * enough in common to be recognised as the same thing.
 */
wxArrayString TokensForMatch(const wxString& text);

/**
 * A title with its parenthesised tail removed.
 *
 * "Destination Calabria (feat. Crystal Waters) [Radio Edit]" is one track
 * whose name carries three claims, and the file sharing it will carry any
 * subset of them -- usually none. Demanding the whole string rejects the
 * right file; what has to be demanded is the part in front, and the rest
 * is worth points if it happens to be there too.
 *
 * Returns the whole title when there is nothing outside the brackets.
 */
wxString CoreTitle(const wxString& title);

/** The keywords to send to the network for a track: artist, then title. */
wxString SearchKeywordsFor(const CPlaylistTrack& track);

/**
 * How well a search result answers a track, or -1 to reject it outright.
 *
 * Rejected: anything that is not a lossless format, anything whose name
 * does not carry the whole title, and anything whose size does not fit its
 * running time -- too small to be lossless, or so large it is a whole
 * album rather than the one track.
 *
 * Accepted results are ordered by how much of the artist the name also
 * carries, then by how many people have the file: between two plausible
 * candidates, the one more of the network is holding is the one that will
 * actually finish downloading.
 *
 * @param track The track being searched for.
 * @param fileName The name of the candidate, as the network gave it.
 * @param fileSize Its size in bytes.
 * @param sourceCount How many sources the search reported.
 */
int ScorePlaylistCandidate(const CPlaylistTrack& track,
	const CPath& fileName, uint64 fileSize, uint32 sourceCount);

#endif // PLAYLIST_H
// File_checked_for_headers
