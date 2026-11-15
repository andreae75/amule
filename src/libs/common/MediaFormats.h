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

#ifndef MEDIAFORMATS_H
#define MEDIAFORMATS_H

class CPath;

/**
 * What counts as high definition, by format.
 *
 * The eD2k network has no file type for it: a search can ask for audio or
 * for video and no more, so "HD" is a judgement made here, on the results,
 * from the extension and the name. Two callers need the same judgement --
 * the HD entries of the search filter and the playlist importer picking
 * between candidates -- which is why it lives down here with the string
 * helpers rather than beside either of them.
 */

/** True for the lossless / high-definition audio formats. */
bool IsHDAudioFileName(const CPath& fileName);

/**
 * True for the DSD formats among them. They are told apart from the rest
 * because their bit rates are in another league -- around ten times a
 * CD-quality FLAC -- so any judgement made from a file's size against its
 * running time has to know which of the two it is looking at.
 */
bool IsDSDFileName(const CPath& fileName);

/**
 * True for a video file in an HD container whose name does not announce an
 * SD source. Neither half is conclusive on its own: the container rules out
 * the formats nobody releases HD in, the name rules out the SD rip that was
 * remuxed into one of the containers that are left.
 */
bool IsHDVideoFileName(const CPath& fileName);

#endif // MEDIAFORMATS_H
// File_checked_for_headers
