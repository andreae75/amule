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

#ifndef PLAYLISTIMPORTDLG_H
#define PLAYLISTIMPORTDLG_H

#include "Playlist.h"

#include <wx/dialog.h>
#include <wx/listctrl.h>		// Needed for wxListEvent
#include <wx/timer.h>

#include <vector>

class CSearchFile;
class wxButton;
class wxChoice;
class wxGauge;
class wxListCtrl;
class wxStaticText;
class wxTextCtrl;


/**
 * Searches the network for the tracks of a playlist, one at a time.
 *
 * The network offers no way to ask for a piece of music: there is one
 * keyword search, it runs against one server list at a time, and only one
 * of them can be in flight -- CSearchList keeps a single m_currentSearch.
 * So an import is a queue: search a track, wait for the search to end,
 * judge what came back, drop the results, take the next track. A hundred
 * tracks is therefore the better part of an hour, which is why this is a
 * window with a progress bar and a Stop button rather than a busy cursor.
 *
 * What it does not do is download anything by itself. Names on this
 * network are written by whoever shared the file, and the best candidate
 * for a track is regularly the wrong recording, a fake, or an album that
 * happens to contain it. The importer proposes; the user ticks the rows
 * that are right and presses the button.
 */
class CPlaylistImportDlg : public wxDialog
{
public:
	CPlaylistImportDlg(wxWindow* parent);
	~CPlaylistImportDlg();

	/**
	 * Called by CSearchDlg when a search has finished, whichever way it
	 * ended -- the network ran out of servers, Kad gave up, or the user
	 * pressed Stop. Ignored unless an import is running.
	 */
	void OnSearchFinished();

private:
	//! One row: a track, and the best answer the network gave for it.
	struct CImportRow
	{
		CImportRow()
			: candidate(NULL), score(-1), queued(false), alreadyHave(false) {}

		//! Our own copy: the search results it came from are freed as
		//! soon as the track has been judged, and this has to outlive
		//! them by however long the user takes to make up their mind.
		CSearchFile* candidate;
		int score;
		bool queued;
		//! A result matched, but it is one aMule already has, is
		//! downloading, or was cancelled. Nothing to propose, and worth
		//! saying so rather than reporting the track as not found.
		bool alreadyHave;
	};

	void BuildWindow();
	void FillList();

	/**
	 * Sizes the columns to the window.
	 *
	 * Unlike the lists in the main window -- which are owner-drawn, hold
	 * no text at all, and therefore have their columns scaled by
	 * proportion (see CMuleListCtrl::FitColumnsToWidth()) -- every cell
	 * here is a string, so the widths can be measured from what is
	 * actually in them.
	 *
	 * @param measureContent Re-measure the text, which is worth doing
	 *        when the contents changed and wasteful on every drag of the
	 *        window edge. When false only the leftover is redistributed.
	 */
	void FitColumns(bool measureContent);
	void UpdateRow(size_t index);
	void UpdateButtons();
	void SetStatus(const wxString& text);

	void StartNextSearch();
	void FinishCurrentSearch();
	void StopImport(const wxString& reason);

	void OnBrowse(wxCommandEvent& event);
	void OnStart(wxCommandEvent& event);
	void OnStop(wxCommandEvent& event);
	void OnDownload(wxCommandEvent& event);
	void OnCloseWindow(wxCloseEvent& event);
	void OnCloseButton(wxCommandEvent& event);
	void OnListMenu(wxListEvent& event);
	void OnTickAll(wxCommandEvent& event);
	void OnTickNone(wxCommandEvent& event);
	void OnTickInvert(wxCommandEvent& event);
	void OnTickSelected(wxCommandEvent& event);
	void OnUntickSelected(wxCommandEvent& event);
	void OnSearchByHand(wxCommandEvent& event);
	void OnCharHook(wxKeyEvent& event);
	void OnSize(wxSizeEvent& event);

	/**
	 * Ticks or unticks every row at once.
	 *
	 * @param tick What to set them to, ignored when inverting.
	 * @param invert Give each row the opposite of what it has now.
	 *
	 * Only rows with a candidate can be ticked: a row with nothing found,
	 * or one already sent to the queue, has nothing to download and stays
	 * clear whatever is asked.
	 */
	void SetAllTicks(bool tick, bool invert = false);

	/** Ticks or unticks the rows the user has highlighted. */
	void SetSelectedTicks(bool tick);

	/**
	 * True if this row is one the user is pointing at.
	 *
	 * The tick if the platform gave us tickable boxes, and the highlight
	 * otherwise -- wxListCtrl::EnableCheckBoxes() is not honoured
	 * everywhere, and a window whose only way of choosing a row silently
	 * does nothing is worse than one that falls back to selection.
	 */
	bool IsRowChosen(size_t index) const;

	/** True once a track has an answer, so a second run can skip it. */
	bool IsAnswered(size_t index) const;
	void OnSearchTimeout(wxTimerEvent& event);

	CPlaylist m_playlist;
	std::vector<CImportRow> m_rows;

	//! The track being searched for, or the number of tracks when the
	//! import has run to the end.
	size_t m_current;
	bool m_running;
	//! True between starting a search and judging it. The end of a search
	//! can be announced twice -- once by the network, once by the timeout
	//! stopping it -- and judging it twice would throw away the results of
	//! the search that had just been started in its place.
	bool m_searchInFlight;
	//! Seconds the current search has been running, for the countdown and
	//! for the budget.
	int m_elapsed;
	//! The row the context menu was opened on, -1 if none.
	long m_menuRow;
	//! The id of the search in flight, so that late results from a
	//! previous one are not counted against the current track.
	uint32 m_searchID;

	wxTextCtrl* m_path;
	wxListCtrl* m_list;
	wxGauge* m_gauge;
	wxStaticText* m_status;
	wxChoice* m_category;
	//! Which network to search, as in the search panel: local server,
	//! every server, or Kad.
	wxChoice* m_network;
	//! How long one track may take before the queue moves on.
	class wxSpinCtrl* m_budget;
	wxButton* m_startButton;
	wxButton* m_stopButton;
	wxButton* m_downloadButton;

	//! Ticks once a second while a search runs: it shows the user that
	//! something is still happening, and it enforces the budget. A search
	//! that never ends must not stall the queue behind it.
	wxTimer m_timeout;

	//! Whether the platform actually gave us the check boxes we asked
	//! for. When it did not, the highlight stands in for them.
	bool m_hasCheckBoxes;

	DECLARE_EVENT_TABLE()
};

#endif // PLAYLISTIMPORTDLG_H
// File_checked_for_headers
