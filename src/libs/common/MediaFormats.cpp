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

#include "MediaFormats.h"

#include "Path.h"


// The lossless / high-definition audio formats. The eD2k network has no file
// type of its own for them, so "HD audio" is an audio search whose results are
// narrowed down by extension on our side.
static const wxChar* const s_HDAudioExtensions[] = {
	wxT("aif"),	// Audio Interchange File Format (uncompressed PCM)
	wxT("aifc"),
	wxT("aiff"),
	wxT("alac"),	// Apple Lossless
	wxT("ape"),	// Monkey's Audio
	wxT("dff"),	// DSDIFF (DSD)
	wxT("dsd"),	// raw DSD
	wxT("dsf"),	// DSD Stream File (DSD)
	wxT("flac"),
	wxT("ofr"),	// OptimFROG
	wxT("ofs"),	// OptimFROG DualStream
	wxT("shn"),	// Shorten
	wxT("tak"),	// Tom's Lossless Audio Kompressor
	wxT("tta"),	// True Audio
	wxT("wav"),	// uncompressed PCM
	wxT("wv")	// WavPack
};


bool IsHDAudioFileName(const CPath& fileName)
{
	const wxString ext = fileName.GetExt().Lower();
	if (ext.IsEmpty()) {
		return false;
	}

	for (size_t i = 0; i < WXSIZEOF(s_HDAudioExtensions); ++i) {
		if (ext == s_HDAudioExtensions[i]) {
			return true;
		}
	}

	return false;
}


// The DSD family, a subset of the list above.
static const wxChar* const s_DSDExtensions[] = {
	wxT("dff"),	// DSDIFF
	wxT("dsd"),	// raw DSD
	wxT("dsf")	// DSD Stream File
};


bool IsDSDFileName(const CPath& fileName)
{
	const wxString ext = fileName.GetExt().Lower();
	if (ext.IsEmpty()) {
		return false;
	}

	for (size_t i = 0; i < WXSIZEOF(s_DSDExtensions); ++i) {
		if (ext == s_DSDExtensions[i]) {
			return true;
		}
	}

	return false;
}


// The containers HD video is actually released in. avi/mpg/wmv/rm & co - which
// on this network means an SD rip - are simply not accepted as HD video.
static const wxChar* const s_HDVideoExtensions[] = {
	wxT("m2ts"),	// Blu-ray BDAV stream
	wxT("m4v"),
	wxT("mkv"),
	wxT("mp4"),
	wxT("mts"),	// AVCHD stream
	wxT("ts"),	// MPEG transport stream
	wxT("webm")
};

// Resolutions and sources that are below HD whatever the container is: a
// release advertising one of these in its name is not HD video.
static const wxChar* const s_SDVideoMarkers[] = {
	wxT("240p"),
	wxT("360p"),
	wxT("480i"),
	wxT("480p"),
	wxT("576i"),
	wxT("576p"),
	wxT("cam-rip"),
	wxT("camrip"),
	wxT("dvdrip"),
	wxT("dvdscr"),
	wxT("telesync"),
	wxT("vhsrip")
};


bool IsHDVideoFileName(const CPath& fileName)
{
	const wxString ext = fileName.GetExt().Lower();
	if (ext.IsEmpty()) {
		return false;
	}

	bool knownContainer = false;
	for (size_t i = 0; i < WXSIZEOF(s_HDVideoExtensions); ++i) {
		if (ext == s_HDVideoExtensions[i]) {
			knownContainer = true;
			break;
		}
	}

	if (!knownContainer) {
		return false;
	}

	// An SD rip stays an SD rip once remuxed into an HD container
	const wxString name = fileName.GetPrintable().Lower();
	for (size_t i = 0; i < WXSIZEOF(s_SDVideoMarkers); ++i) {
		if (name.Find(s_SDVideoMarkers[i]) != wxNOT_FOUND) {
			return false;
		}
	}

	return true;
}
// File_checked_for_headers
