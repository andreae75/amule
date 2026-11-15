#include <muleunit/test.h>
#include <common/Path.h>
#include "Playlist.h"

using namespace muleunit;

DECLARE_SIMPLE(Playlist)


//! A track as the Apple Music export writes them.
static CPlaylistTrack MakeTrack(const wxString& title, const wxString& artist,
	uint32 durationMs)
{
	CPlaylistTrack track;
	track.title = title;
	track.artist = artist;
	track.durationMs = durationMs;

	return track;
}


TEST(Playlist, TokensDropPunctuationAndNoise)
{
	const wxArrayString tokens =
		TokensForMatch("Destination Calabria (feat. Crystal Waters) [Radio Edit]");

	ASSERT_EQUALS(4u, (unsigned)tokens.GetCount());
	ASSERT_EQUALS(wxString("destination"), tokens[0]);
	ASSERT_EQUALS(wxString("calabria"), tokens[1]);
	ASSERT_EQUALS(wxString("crystal"), tokens[2]);
	ASSERT_EQUALS(wxString("waters"), tokens[3]);

	// Underscores, dashes and dots separate words just like spaces do, and
	// the extension is noise like the rest
	const wxArrayString fromFile =
		TokensForMatch("Alex_Gaudino-Destination.Calabria.flac");
	ASSERT_EQUALS(4u, (unsigned)fromFile.GetCount());
	ASSERT_EQUALS(wxString("alex"), fromFile[0]);
	ASSERT_EQUALS(wxString("calabria"), fromFile[3]);
}


TEST(Playlist, SearchKeywordsPutArtistFirst)
{
	const CPlaylistTrack track =
		MakeTrack("Ride", "twenty one pilots", 214505);

	ASSERT_EQUALS(wxString("twenty one pilots ride"), SearchKeywordsFor(track));

	// The brackets stay out of the search: every extra word is one more
	// thing the shared file has to be called
	const CPlaylistTrack decorated = MakeTrack(
		"Destination Calabria (feat. Crystal Waters) [Radio Edit]",
		"Alex Gaudino", 223112);
	ASSERT_EQUALS(wxString("alex gaudino destination calabria"),
		SearchKeywordsFor(decorated));
}


TEST(Playlist, CoreTitleDropsTheBrackets)
{
	ASSERT_EQUALS(wxString("Destination Calabria"),
		CoreTitle("Destination Calabria (feat. Crystal Waters) [Radio Edit]"));
	ASSERT_EQUALS(wxString("Ride"), CoreTitle("Ride"));

	// Nothing outside the brackets: keep the lot rather than nothing
	ASSERT_EQUALS(wxString("(Something)"), CoreTitle("(Something)"));
}


TEST(Playlist, WhatIsInBracketsIsNotRequired)
{
	// The real first track of the user's export, and the name the file
	// sharing it actually has
	const CPlaylistTrack track = MakeTrack(
		"Destination Calabria (feat. Crystal Waters) [Radio Edit]",
		"Alex Gaudino", 223112);

	const int plain = ScorePlaylistCandidate(track,
		CPath("Alex Gaudino - Destination Calabria.flac"), 25000000, 10);
	ASSERT_TRUE(plain > 0);

	// ... but a file that does carry the detail is the better answer
	const int detailed = ScorePlaylistCandidate(track,
		CPath("Alex Gaudino - Destination Calabria (feat. Crystal Waters).flac"),
		25000000, 10);
	ASSERT_TRUE(detailed > plain);
}


TEST(Playlist, AcceptsAPlausibleLosslessFile)
{
	// 3:43 of FLAC at about 900 kbit/s
	const CPlaylistTrack track =
		MakeTrack("Destination Calabria", "Alex Gaudino", 223112);

	const int score = ScorePlaylistCandidate(track,
		CPath("Alex Gaudino - Destination Calabria.flac"), 25000000, 12);

	ASSERT_TRUE(score > 0);
}


TEST(Playlist, RejectsWhatIsNotLossless)
{
	const CPlaylistTrack track =
		MakeTrack("Destination Calabria", "Alex Gaudino", 223112);

	ASSERT_EQUALS(-1, ScorePlaylistCandidate(track,
		CPath("Alex Gaudino - Destination Calabria.mp3"), 8900000, 400));
	ASSERT_EQUALS(-1, ScorePlaylistCandidate(track,
		CPath("Alex Gaudino - Destination Calabria.m4a"), 8900000, 400));
}


TEST(Playlist, RejectsAnIncompleteTitle)
{
	const CPlaylistTrack track =
		MakeTrack("Destination Calabria", "Alex Gaudino", 223112);

	// Half the title is not the title
	ASSERT_EQUALS(-1, ScorePlaylistCandidate(track,
		CPath("Alex Gaudino - Destination.flac"), 25000000, 12));
}


TEST(Playlist, RejectsSizesThatCannotBeTheTrack)
{
	const CPlaylistTrack track =
		MakeTrack("Destination Calabria", "Alex Gaudino", 223112);
	const CPath name("Alex Gaudino - Destination Calabria.flac");

	// 320 kbit/s in a .flac wrapper: mislabelled, whatever it is
	ASSERT_EQUALS(-1, ScorePlaylistCandidate(track, name, 8900000, 50));

	// 700 MB for three minutes and a half: an album, or a disc
	ASSERT_EQUALS(-1, ScorePlaylistCandidate(track, name, 700000000, 50));

	// DSD is allowed to be much larger than FLAC
	ASSERT_TRUE(ScorePlaylistCandidate(track,
		CPath("Alex Gaudino - Destination Calabria.dsf"), 180000000, 5) > 0);

	// With no running time to check against, size cannot be judged
	const CPlaylistTrack unknown =
		MakeTrack("Destination Calabria", "Alex Gaudino", 0);
	ASSERT_TRUE(ScorePlaylistCandidate(unknown, name, 700000000, 5) > 0);
}


TEST(Playlist, AShortTitleNeedsItsArtist)
{
	const CPlaylistTrack track = MakeTrack("Ride", "twenty one pilots", 214505);

	// "Ride" alone matches half the music ever shared
	ASSERT_EQUALS(-1, ScorePlaylistCandidate(track,
		CPath("Ride.flac"), 24000000, 30));

	ASSERT_TRUE(ScorePlaylistCandidate(track,
		CPath("twenty one pilots - Ride.flac"), 24000000, 30) > 0);
}


TEST(Playlist, TheArtistOutweighsTheCrowd)
{
	const CPlaylistTrack track =
		MakeTrack("Destination Calabria", "Alex Gaudino", 223112);

	const int named = ScorePlaylistCandidate(track,
		CPath("Alex Gaudino - Destination Calabria.flac"), 25000000, 2);
	const int popular = ScorePlaylistCandidate(track,
		CPath("Destination Calabria.flac"), 25000000, 90);

	ASSERT_TRUE(named > popular);
}


TEST(Playlist, ReadsTheExportedShape)
{
	const wxString text =
		"{\n"
		"  \"playlist\": {\n"
		"    \"name\": \"[NDR] EDM\",\n"
		"    \"track_count\": 2,\n"
		"    \"tracks\": [\n"
		"      { \"position\": 1, \"title\": \"Destination Calabria\",\n"
		"        \"artist\": \"Alex Gaudino\", \"album\": \"Destination Calabria\",\n"
		"        \"duration_ms\": 223112 },\n"
		"      { \"position\": 2, \"title\": \"Ride\",\n"
		"        \"artist\": \"twenty one pilots\", \"album\": \"Blurryface\",\n"
		"        \"duration_ms\": 214505 }\n"
		"    ]\n"
		"  }\n"
		"}\n";

	CPlaylist playlist;
	wxString error;
	ASSERT_TRUE(playlist.LoadFromText(text, &error));
	ASSERT_EQUALS(wxString("[NDR] EDM"), playlist.GetName());
	ASSERT_EQUALS(2u, (unsigned)playlist.GetTrackCount());
	ASSERT_EQUALS(wxString("Ride"), playlist.GetTrack(1).title);
	ASSERT_EQUALS(wxString("Blurryface"), playlist.GetTrack(1).album);
	ASSERT_EQUALS(214505u, (unsigned)playlist.GetTrack(1).durationMs);
}


TEST(Playlist, ReadsOtherShapesAndSpellings)
{
	// A bare array of tracks, with the other spelling of the keys
	CPlaylist playlist;
	ASSERT_TRUE(playlist.LoadFromText(
		"[{\"name\": \"Ride\", \"artistName\": \"twenty one pilots\","
		" \"durationMs\": 214505}]"));
	ASSERT_EQUALS(1u, (unsigned)playlist.GetTrackCount());
	ASSERT_EQUALS(wxString("twenty one pilots"), playlist.GetTrack(0).artist);

	// Tracks at the top level
	ASSERT_TRUE(playlist.LoadFromText(
		"{\"tracks\": [{\"title\": \"Ride\"}]}"));
	ASSERT_EQUALS(1u, (unsigned)playlist.GetTrackCount());

	// A track with no title is skipped, not fatal
	ASSERT_TRUE(playlist.LoadFromText(
		"{\"tracks\": [{\"album\": \"x\"}, {\"title\": \"Ride\"}]}"));
	ASSERT_EQUALS(1u, (unsigned)playlist.GetTrackCount());
}


TEST(Playlist, RefusesWhatItCannotUse)
{
	CPlaylist playlist;
	wxString error;

	ASSERT_TRUE(!playlist.LoadFromText("{ not json", &error));
	ASSERT_TRUE(!error.IsEmpty());

	error.Clear();
	ASSERT_TRUE(!playlist.LoadFromText("{\"playlist\": {\"name\": \"x\"}}", &error));
	ASSERT_TRUE(!error.IsEmpty());

	error.Clear();
	ASSERT_TRUE(!playlist.LoadFromText("{\"tracks\": []}", &error));
	ASSERT_TRUE(!error.IsEmpty());
}
