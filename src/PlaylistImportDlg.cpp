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

// NeRvOuX: local core only -- see the "Import a playlist..." button in muuli_wdr.cpp.
#ifndef CLIENT_GUI

#include "PlaylistImportDlg.h"

#include <tags/FileTags.h>

#include "amule.h"			// Needed for theApp
#include "amuleDlg.h"			// Needed for CamuleDlg
#include "GuiEvents.h"			// Needed for CoreNotify_Search_Add_Download
#include "kademlia/kademlia/Kademlia.h"
#include "Logger.h"
#include "OtherFunctions.h"		// Needed for CastItoXBytes
#include "Preferences.h"
#include "SearchDlg.h"
#include "SearchFile.h"
#include "SearchList.h"

#include <common/Format.h>

#include <wx/button.h>
#include <wx/choice.h>
#include <wx/menu.h>
#include <wx/filedlg.h>
#include <wx/gauge.h>
#include <wx/listctrl.h>
#include <wx/msgdlg.h>
#include <wx/sizer.h>
#include <wx/spinctrl.h>
#include <wx/stattext.h>
#include <wx/textctrl.h>


namespace {

enum {
	ID_PLAYLIST_BROWSE = wxID_HIGHEST + 700,
	ID_PLAYLIST_START,
	ID_PLAYLIST_STOP,
	ID_PLAYLIST_DOWNLOAD,
	ID_PLAYLIST_TIMEOUT,
	ID_PLAYLIST_SEARCHTYPE,
	ID_PLAYLIST_LIST,
	ID_PLAYLIST_TICK_ALL,
	ID_PLAYLIST_TICK_NONE,
	ID_PLAYLIST_TICK_INVERT,
	ID_PLAYLIST_TICK_SELECTED,
	ID_PLAYLIST_UNTICK_SELECTED,
	ID_PLAYLIST_SEARCH_BY_HAND
};

enum {
	COL_POSITION = 0,
	COL_TITLE,
	COL_ARTIST,
	COL_STATE,
	COL_CANDIDATE,
	COL_SIZE,
	COL_SOURCES
};

//! Search ids live in one space shared with the search pane, which counts
//! up from one. Starting here keeps an import from ever landing on the id
//! of a search the user started by hand -- results would be filed against
//! the wrong track, and the wrong tab would fill up.
const uint32 FIRST_IMPORT_SEARCH_ID = 0x40000000;

//! Seconds to give one track before moving on, and the range the user may
//! set it to.
//!
//! This is the number that decides how long an import takes, and the first
//! guess at it -- three minutes, meant only to catch a search that never
//! ends -- turned a hundred tracks into a night's work. A global search
//! asks one server every 750 ms and only stops when the list runs out, so
//! left to itself it takes as long as the server list is: it does not stop
//! early because it has found something, and there is nothing to find on
//! the six hundredth server that was not on the first ten.
//!
//! Forty-five seconds covers the servers that answer at all. Raising it
//! buys the tail of a long list; lowering it buys tracks per hour.
const int DEFAULT_SECONDS_PER_TRACK = 45;
const int MIN_SECONDS_PER_TRACK = 5;
const int MAX_SECONDS_PER_TRACK = 600;

} // namespace


wxBEGIN_EVENT_TABLE(CPlaylistImportDlg, wxDialog)
	EVT_BUTTON(ID_PLAYLIST_BROWSE, CPlaylistImportDlg::OnBrowse)
	EVT_BUTTON(ID_PLAYLIST_START, CPlaylistImportDlg::OnStart)
	EVT_BUTTON(ID_PLAYLIST_STOP, CPlaylistImportDlg::OnStop)
	EVT_BUTTON(ID_PLAYLIST_DOWNLOAD, CPlaylistImportDlg::OnDownload)
	EVT_BUTTON(wxID_CANCEL, CPlaylistImportDlg::OnCloseButton)
	EVT_TIMER(ID_PLAYLIST_TIMEOUT, CPlaylistImportDlg::OnSearchTimeout)
	EVT_CLOSE(CPlaylistImportDlg::OnCloseWindow)

	EVT_LIST_ITEM_RIGHT_CLICK(ID_PLAYLIST_LIST, CPlaylistImportDlg::OnListMenu)
	EVT_MENU(ID_PLAYLIST_TICK_ALL, CPlaylistImportDlg::OnTickAll)
	EVT_MENU(ID_PLAYLIST_TICK_NONE, CPlaylistImportDlg::OnTickNone)
	EVT_MENU(ID_PLAYLIST_TICK_INVERT, CPlaylistImportDlg::OnTickInvert)
	EVT_MENU(ID_PLAYLIST_TICK_SELECTED, CPlaylistImportDlg::OnTickSelected)
	EVT_MENU(ID_PLAYLIST_UNTICK_SELECTED, CPlaylistImportDlg::OnUntickSelected)
	EVT_MENU(ID_PLAYLIST_SEARCH_BY_HAND, CPlaylistImportDlg::OnSearchByHand)
	EVT_CHAR_HOOK(CPlaylistImportDlg::OnCharHook)
	EVT_SIZE(CPlaylistImportDlg::OnSize)
wxEND_EVENT_TABLE()


CPlaylistImportDlg::CPlaylistImportDlg(wxWindow* parent)
	: wxDialog(parent, wxID_ANY, _("Import a playlist"),
		wxDefaultPosition, wxSize(900, 560),
		wxDEFAULT_DIALOG_STYLE | wxRESIZE_BORDER),
	  m_current(0),
	  m_running(false),
	  m_searchInFlight(false),
	  m_elapsed(0),
	  m_menuRow(-1),
	  m_searchID(FIRST_IMPORT_SEARCH_ID),
	  m_path(NULL),
	  m_list(NULL),
	  m_gauge(NULL),
	  m_status(NULL),
	  m_category(NULL),
	  m_network(NULL),
	  m_budget(NULL),
	  m_startButton(NULL),
	  m_stopButton(NULL),
	  m_downloadButton(NULL),
	  m_timeout(this, ID_PLAYLIST_TIMEOUT),
	  m_hasCheckBoxes(false)
{
	BuildWindow();
	UpdateButtons();

	SetStatus(m_hasCheckBoxes
		? _("Choose a playlist file to begin.")
		: _("Choose a playlist file to begin. This build has no tick boxes, "
			"so the highlighted rows are the ones that get downloaded."));
}


CPlaylistImportDlg::~CPlaylistImportDlg()
{
	for (size_t i = 0; i < m_rows.size(); ++i) {
		delete m_rows[i].candidate;
	}
}


void CPlaylistImportDlg::BuildWindow()
{
	wxBoxSizer* outer = new wxBoxSizer(wxVERTICAL);

	wxBoxSizer* fileRow = new wxBoxSizer(wxHORIZONTAL);
	fileRow->Add(new wxStaticText(this, wxID_ANY, _("Playlist:")),
		wxSizerFlags().CenterVertical().Border(wxALL, 5));
	m_path = new wxTextCtrl(this, wxID_ANY, wxEmptyString,
		wxDefaultPosition, wxDefaultSize, wxTE_READONLY);
	fileRow->Add(m_path, wxSizerFlags(1).CenterVertical().Border(wxALL, 5));
	fileRow->Add(new wxButton(this, ID_PLAYLIST_BROWSE, _("Browse...")),
		wxSizerFlags().CenterVertical().Border(wxALL, 5));
	outer->Add(fileRow, wxSizerFlags().Expand());

	m_list = new wxListCtrl(this, ID_PLAYLIST_LIST, wxDefaultPosition, wxDefaultSize,
		wxLC_REPORT | wxLC_HRULES | wxLC_VRULES);
	// Asked for, not assumed: the return value says whether this build of
	// wx on this platform actually has them.
	m_hasCheckBoxes = m_list->EnableCheckBoxes(true);
	m_list->InsertColumn(COL_POSITION, _("#"), wxLIST_FORMAT_RIGHT, 40);
	m_list->InsertColumn(COL_TITLE, _("Title"), wxLIST_FORMAT_LEFT, 200);
	m_list->InsertColumn(COL_ARTIST, _("Artist"), wxLIST_FORMAT_LEFT, 140);
	m_list->InsertColumn(COL_STATE, _("State"), wxLIST_FORMAT_LEFT, 90);
	m_list->InsertColumn(COL_CANDIDATE, _("Best match"), wxLIST_FORMAT_LEFT, 260);
	m_list->InsertColumn(COL_SIZE, _("Size"), wxLIST_FORMAT_RIGHT, 80);
	m_list->InsertColumn(COL_SOURCES, _("Sources"), wxLIST_FORMAT_RIGHT, 60);
	outer->Add(m_list, wxSizerFlags(1).Expand().Border(wxALL, 5));

	m_gauge = new wxGauge(this, wxID_ANY, 100);
	outer->Add(m_gauge, wxSizerFlags().Expand().Border(wxLEFT | wxRIGHT, 5));

	m_status = new wxStaticText(this, wxID_ANY, wxEmptyString);
	outer->Add(m_status, wxSizerFlags().Expand().Border(wxALL, 5));

	wxBoxSizer* buttons = new wxBoxSizer(wxHORIZONTAL);

	buttons->Add(new wxStaticText(this, wxID_ANY, _("Type")),
		wxSizerFlags().CenterVertical().Border(wxALL, 5));
	m_network = new wxChoice(this, ID_PLAYLIST_SEARCHTYPE);
	m_network->Append(_("Local"));
	m_network->Append(_("Global"));
	m_network->Append(_("Kad"));
	// Global by default: the local server alone answers in a second but
	// knows a fraction of the network, and an import that finds nothing
	// is worth less than one that takes an hour.
	m_network->SetSelection(1);
	buttons->Add(m_network, wxSizerFlags().CenterVertical().Border(wxALL, 5));

	buttons->Add(new wxStaticText(this, wxID_ANY, _("Seconds per track:")),
		wxSizerFlags().CenterVertical().Border(wxALL, 5));
	m_budget = new wxSpinCtrl(this, wxID_ANY,
		wxString::Format("%d", DEFAULT_SECONDS_PER_TRACK),
		wxDefaultPosition, wxSize(70, -1), wxSP_ARROW_KEYS,
		MIN_SECONDS_PER_TRACK, MAX_SECONDS_PER_TRACK,
		DEFAULT_SECONDS_PER_TRACK);
	m_budget->SetToolTip(
		_("A global search does not stop when it has found something: it "
			"asks every server it knows, one every 750 ms. This is how "
			"long a track is given before the queue moves on."));
	buttons->Add(m_budget, wxSizerFlags().CenterVertical().Border(wxALL, 5));

	buttons->Add(new wxStaticText(this, wxID_ANY, _("Category:")),
		wxSizerFlags().CenterVertical().Border(wxALL, 5));
	m_category = new wxChoice(this, wxID_ANY);
	m_category->Append(_("Main"));
	for (unsigned i = 1; i < theApp->glob_prefs->GetCatCount(); ++i) {
		m_category->Append(theApp->glob_prefs->GetCategory(i)->title);
	}
	m_category->SetSelection(0);
	buttons->Add(m_category, wxSizerFlags().CenterVertical().Border(wxALL, 5));

	buttons->AddStretchSpacer();

	buttons->Add(new wxButton(this, ID_PLAYLIST_TICK_ALL, _("Tick all found")),
		wxSizerFlags().Border(wxALL, 5));

	m_startButton = new wxButton(this, ID_PLAYLIST_START, _("Start searching"));
	buttons->Add(m_startButton, wxSizerFlags().Border(wxALL, 5));
	m_stopButton = new wxButton(this, ID_PLAYLIST_STOP, _("Stop"));
	buttons->Add(m_stopButton, wxSizerFlags().Border(wxALL, 5));
	m_downloadButton = new wxButton(this, ID_PLAYLIST_DOWNLOAD,
		_("Download ticked"));
	buttons->Add(m_downloadButton, wxSizerFlags().Border(wxALL, 5));
	buttons->Add(new wxButton(this, wxID_CANCEL, _("Close")),
		wxSizerFlags().Border(wxALL, 5));

	outer->Add(buttons, wxSizerFlags().Expand());

	SetSizer(outer);
	Layout();
}


bool CPlaylistImportDlg::IsAnswered(size_t index) const
{
	// A track is answered once there is something to show for it: a
	// candidate to tick, or the news that aMule already has the file. A
	// second run over the same playlist fills the gaps and leaves the
	// rest alone -- searching again for a file that is downloading right
	// now would cost a minute to learn nothing.
	return (m_rows[index].candidate != NULL) || m_rows[index].alreadyHave;
}


bool CPlaylistImportDlg::IsRowChosen(size_t index) const
{
	const long item = static_cast<long>(index);

	if (m_hasCheckBoxes) {
		return m_list->IsItemChecked(item);
	}

	return m_list->GetItemState(item, wxLIST_STATE_SELECTED) != 0;
}


void CPlaylistImportDlg::SetAllTicks(bool tick, bool invert)
{
	for (size_t i = 0; i < m_rows.size(); ++i) {
		const long item = static_cast<long>(i);

		// A row with nothing found, or one already queued, has nothing
		// to download: it stays clear whatever was asked for.
		const bool offerable =
			(m_rows[i].candidate != NULL) && !m_rows[i].queued;
		const bool wanted = offerable
			&& (invert ? !IsRowChosen(i) : tick);

		if (m_hasCheckBoxes) {
			m_list->CheckItem(item, wanted);
		} else {
			m_list->SetItemState(item,
				wanted ? wxLIST_STATE_SELECTED : 0, wxLIST_STATE_SELECTED);
		}
	}
}


void CPlaylistImportDlg::SetSelectedTicks(bool tick)
{
	// The highlighted rows, which is what Shift and Ctrl clicking builds
	// up, turned into ticks in one go.
	long item = m_list->GetNextItem(-1,
		wxLIST_NEXT_ALL, wxLIST_STATE_SELECTED);
	while (item != -1) {
		const size_t index = static_cast<size_t>(item);
		if ((index < m_rows.size())
				&& (m_rows[index].candidate != NULL)
				&& !m_rows[index].queued) {
			m_list->CheckItem(item, tick);
		}

		item = m_list->GetNextItem(item,
			wxLIST_NEXT_ALL, wxLIST_STATE_SELECTED);
	}
}


void CPlaylistImportDlg::OnListMenu(wxListEvent& event)
{
	m_menuRow = event.GetIndex();

	wxMenu menu;

	if ((m_menuRow >= 0) && (m_menuRow < (long)m_rows.size())) {
		// The way out when the automatic pick is the wrong recording --
		// a sped-up edit, a live take, an album that merely contains the
		// track. Nothing here can tell those apart from a file name, and
		// the search panel is where a person can.
		menu.Append(ID_PLAYLIST_SEARCH_BY_HAND,
			_("Search for this track by hand..."));
		menu.AppendSeparator();
	}

	if (m_hasCheckBoxes) {
		// Shift and Ctrl clicking builds a highlight; this is how that
		// highlight becomes a set of ticks, which is the thing a hundred
		// rows makes tedious to do one box at a time.
		menu.Append(ID_PLAYLIST_TICK_SELECTED, _("Tick the highlighted rows"));
		menu.Append(ID_PLAYLIST_UNTICK_SELECTED,
			_("Untick the highlighted rows"));
		menu.AppendSeparator();
	}

	menu.Append(ID_PLAYLIST_TICK_ALL, _("Tick all found\tCtrl+A"));
	menu.Append(ID_PLAYLIST_TICK_NONE, _("Tick none"));
	menu.Append(ID_PLAYLIST_TICK_INVERT, _("Invert the ticks"));

	PopupMenu(&menu);
}


void CPlaylistImportDlg::OnSearchByHand(wxCommandEvent& WXUNUSED(event))
{
	if ((m_menuRow < 0) || (m_menuRow >= (long)m_rows.size())) {
		return;
	}

	if (theApp->amuledlg->m_searchwnd == NULL) {
		return;
	}

	const CPlaylistTrack& track =
		m_playlist.GetTrack(static_cast<size_t>(m_menuRow));

	// The same keywords the importer used, so what the panel finds is
	// what it found -- and the field is editable, which is the point.
	theApp->amuledlg->m_searchwnd->PrepareSearch(SearchKeywordsFor(track));
	theApp->amuledlg->RevealPane(CamuleDlg::DT_SEARCH_WND);

	if (m_running) {
		// The one search the network allows is taken. Say so rather than
		// let the user press Start and wonder why nothing happens.
		SetStatus(_("The search panel is ready, but this import is using "
			"the one search the network allows. Stop it to search by hand."));
	}
}


void CPlaylistImportDlg::OnTickSelected(wxCommandEvent& WXUNUSED(event))
{
	SetSelectedTicks(true);
}


void CPlaylistImportDlg::OnUntickSelected(wxCommandEvent& WXUNUSED(event))
{
	SetSelectedTicks(false);
}


void CPlaylistImportDlg::OnCharHook(wxKeyEvent& event)
{
	// Before the list control rather than after: the native list view on
	// MSW takes Ctrl+A for its own select-all and never passes it on, so
	// an accelerator table on the dialog is not enough.
	if (event.GetKeyCode() == 'A' && event.ControlDown()) {
		SetAllTicks(true);
		// Let the list have it too, so the rows end up highlighted as
		// well as ticked, which is what Ctrl+A looks like everywhere.
		event.Skip();
		return;
	}

	// Space over a highlighted block ticks it, the way a list of things
	// to choose from usually behaves.
	if ((event.GetKeyCode() == WXK_SPACE) && m_hasCheckBoxes
			&& (m_list->GetSelectedItemCount() > 1)) {
		SetSelectedTicks(true);
		return;
	}

	event.Skip();
}


void CPlaylistImportDlg::OnTickAll(wxCommandEvent& WXUNUSED(event))
{
	SetAllTicks(true);
}


void CPlaylistImportDlg::OnTickNone(wxCommandEvent& WXUNUSED(event))
{
	SetAllTicks(false);
}


void CPlaylistImportDlg::OnTickInvert(wxCommandEvent& WXUNUSED(event))
{
	SetAllTicks(false, true);
}


void CPlaylistImportDlg::SetStatus(const wxString& text)
{
	m_status->SetLabel(text);
	m_status->GetContainingSizer()->Layout();
}


void CPlaylistImportDlg::FillList()
{
	m_list->DeleteAllItems();

	for (size_t i = 0; i < m_playlist.GetTrackCount(); ++i) {
		const CPlaylistTrack& track = m_playlist.GetTrack(i);

		const long item = m_list->InsertItem(
			static_cast<long>(i), wxString::Format("%u", (unsigned)(i + 1)));
		m_list->SetItem(item, COL_TITLE, track.title);
		m_list->SetItem(item, COL_ARTIST, track.artist);
		m_list->SetItem(item, COL_STATE, _("waiting"));
	}

	// Titles and artists are known now; the match column is still empty
	// and simply takes what is left.
	FitColumns(true);
}


void CPlaylistImportDlg::FitColumns(bool measureContent)
{
	if ((m_list == NULL) || (m_list->GetColumnCount() == 0)) {
		return;
	}

	// The one column that is worth any width it can get: file names on
	// this network are long, and it is the column the user reads to
	// decide whether the match is the right recording.
	const int elastic = COL_CANDIDATE;
	// Narrower than this it says nothing at all, and the window is better
	// off with a horizontal scrollbar than with a sliver.
	const int elasticMinimum = 120;

	if (measureContent) {
		for (int i = 0; i < m_list->GetColumnCount(); ++i) {
			// USEHEADER rather than plain AUTOSIZE: a column whose cells
			// are all short still has to fit its own heading.
			m_list->SetColumnWidth(i, wxLIST_AUTOSIZE_USEHEADER);
		}
	}

	int fixed = 0;
	for (int i = 0; i < m_list->GetColumnCount(); ++i) {
		if (i != elastic) {
			fixed += m_list->GetColumnWidth(i);
		}
	}

	// Whatever the other columns did not need goes to the elastic one, so
	// the table ends flush with the window instead of leaving dead space
	// on the right or cutting the names off.
	const int available = m_list->GetClientSize().GetWidth() - fixed;
	m_list->SetColumnWidth(elastic,
		(available > elasticMinimum) ? available : elasticMinimum);
}


void CPlaylistImportDlg::OnSize(wxSizeEvent& event)
{
	// Only the leftover: re-measuring the text of a hundred rows on every
	// pixel of a drag would be paid for by the user's mouse.
	FitColumns(false);

	event.Skip();
}


void CPlaylistImportDlg::UpdateRow(size_t index)
{
	const long item = static_cast<long>(index);
	const CImportRow& row = m_rows[index];

	if (row.queued) {
		m_list->SetItem(item, COL_STATE, _("queued"));
	} else if (row.candidate != NULL) {
		m_list->SetItem(item, COL_STATE, _("found"));
	} else if (row.alreadyHave) {
		m_list->SetItem(item, COL_STATE, _("already have"));
	} else if (index < m_current) {
		m_list->SetItem(item, COL_STATE, _("not found"));
	} else if ((index == m_current) && m_running) {
		m_list->SetItem(item, COL_STATE, _("searching..."));
	} else {
		m_list->SetItem(item, COL_STATE, _("waiting"));
	}

	if (row.candidate != NULL) {
		m_list->SetItem(item, COL_CANDIDATE,
			row.candidate->GetFileName().GetPrintable());
		m_list->SetItem(item, COL_SIZE,
			CastItoXBytes(row.candidate->GetFileSize()));
		m_list->SetItem(item, COL_SOURCES,
			wxString::Format("%u", row.candidate->GetSourceCount()));
		// Found rows are ticked to begin with: the common case is that
		// the user glances down the list and unticks the two that are
		// obviously wrong, not that they tick a hundred by hand. With no
		// tick boxes there is nothing to pre-set -- highlighting them
		// here would fight whatever the user has selected.
		if (m_hasCheckBoxes) {
			m_list->CheckItem(item, true);
		}
	}
}


void CPlaylistImportDlg::UpdateButtons()
{
	const bool loaded = (m_playlist.GetTrackCount() > 0);

	m_startButton->Enable(loaded && !m_running);
	m_stopButton->Enable(m_running);
	m_downloadButton->Enable(loaded && !m_running);
	// Switching network halfway would apply from the next track on, which
	// is a stranger result than simply not allowing it.
	m_network->Enable(!m_running);
	// The budget is read at every tick, so it can be moved mid-run: a user
	// watching the count crawl should be able to cut it there and then.
	m_budget->Enable(loaded);
}


void CPlaylistImportDlg::OnBrowse(wxCommandEvent& WXUNUSED(event))
{
	if (m_running) {
		return;
	}

	wxFileDialog dialog(this, _("Choose a playlist"), wxEmptyString, wxEmptyString,
		_("Playlist files (*.json)|*.json|All files (*.*)|*.*"),
		wxFD_OPEN | wxFD_FILE_MUST_EXIST);

	if (dialog.ShowModal() != wxID_OK) {
		return;
	}

	CPlaylist loaded;
	wxString error;
	if (!loaded.LoadFromFile(CPath(dialog.GetPath()), &error)) {
		wxMessageBox(
			CFormat(_("This playlist could not be read:\n\n%s")) % error,
			_("Import a playlist"), wxOK | wxICON_ERROR, this);
		return;
	}

	for (size_t i = 0; i < m_rows.size(); ++i) {
		delete m_rows[i].candidate;
	}
	m_rows.clear();

	m_playlist = loaded;
	m_rows.resize(m_playlist.GetTrackCount());
	m_current = 0;

	m_path->SetValue(dialog.GetPath());
	FillList();
	m_gauge->SetRange(static_cast<int>(m_playlist.GetTrackCount()));
	m_gauge->SetValue(0);

	SetStatus(CFormat(wxPLURAL("\"%s\": %u track. Only lossless files will be kept.",
		"\"%s\": %u tracks. Only lossless files will be kept.",
		(int)m_playlist.GetTrackCount()))
		% m_playlist.GetName() % (unsigned)m_playlist.GetTrackCount());

	UpdateButtons();
}


void CPlaylistImportDlg::OnStart(wxCommandEvent& WXUNUSED(event))
{
	if (m_running || (m_playlist.GetTrackCount() == 0)) {
		return;
	}

	// The chosen network has to be up, and saying which one is missing is
	// more use than a general "not connected".
	if (m_network->GetSelection() == 2) {
		if (!Kademlia::CKademlia::IsRunning()) {
			wxMessageBox(_("Kad is not running."), _("Import a playlist"),
				wxOK | wxICON_INFORMATION, this);
			return;
		}
	} else if (!theApp->IsConnectedED2K()) {
		wxMessageBox(_("Not connected to an eD2k server."),
			_("Import a playlist"), wxOK | wxICON_INFORMATION, this);
		return;
	}

	// Start over from the first track that has no answer yet, so that a
	// stopped import carries on where it left off.
	m_current = 0;
	while ((m_current < m_rows.size()) && IsAnswered(m_current)) {
		++m_current;
	}

	m_running = true;
	theApp->amuledlg->m_searchwnd->SetPlaylistImport(this);

	UpdateButtons();
	StartNextSearch();
}


void CPlaylistImportDlg::StartNextSearch()
{
	if (!m_running) {
		return;
	}

	// Skip what has already been answered: a second run only fills gaps.
	while ((m_current < m_rows.size()) && IsAnswered(m_current)) {
		++m_current;
	}

	if (m_current >= m_rows.size()) {
		StopImport(_("Done."));
		return;
	}

	const CPlaylistTrack& track = m_playlist.GetTrack(m_current);

	CSearchList::CSearchParams params;
	params.searchString = SearchKeywordsFor(track);
	params.typeText = ED2KFTSTR_AUDIO_HD;

	if (params.searchString.IsEmpty()) {
		// Nothing to search for. Count it as answered and move on.
		UpdateRow(m_current);
		++m_current;
		CallAfter(&CPlaylistImportDlg::StartNextSearch);
		return;
	}

	SearchType type = GlobalSearch;
	switch (m_network->GetSelection()) {
		case 0:	type = LocalSearch;	break;
		case 2:	type = KadSearch;	break;
		default:			break;
	}

	++m_searchID;
	uint32 searchID = m_searchID;

	const wxString error =
		theApp->searchlist->StartNewSearch(&searchID, type, params);
	if (!error.IsEmpty()) {
		AddLogLineC(CFormat(_("Playlist import: %s")) % error);
		StopImport(error);
		return;
	}

	// Kad hands back an id of its own choosing; ed2k keeps the one given.
	m_searchID = searchID;

	m_searchInFlight = true;
	m_elapsed = 0;

	m_list->SetItem(static_cast<long>(m_current), COL_STATE, _("searching..."));
	m_list->EnsureVisible(static_cast<long>(m_current));

	SetStatus(CFormat(_("Searching %u of %u: %s"))
		% (unsigned)(m_current + 1)
		% (unsigned)m_rows.size()
		% params.searchString);

	// One tick a second, not one shot at the end: the count on screen is
	// the only sign from outside that the queue is alive, and a run that
	// stalls should be visible as a number that stops rather than as a
	// window that looks the same either way.
	m_timeout.Start(1000);
}


void CPlaylistImportDlg::OnSearchFinished()
{
	if (!m_running || !m_searchInFlight) {
		return;
	}

	m_timeout.Stop();

	// Out of the notification: the next search is started from a fresh
	// event, not from inside the one telling us this search is over.
	CallAfter(&CPlaylistImportDlg::FinishCurrentSearch);
}


void CPlaylistImportDlg::FinishCurrentSearch()
{
	// Once per search, whichever of the two announcements gets here first:
	// the network saying it is over, or the budget running out and
	// stopping it -- which makes the network say it is over as well.
	if (!m_running || !m_searchInFlight || (m_current >= m_rows.size())) {
		return;
	}

	m_searchInFlight = false;
	m_timeout.Stop();

	const CPlaylistTrack& track = m_playlist.GetTrack(m_current);
	const CSearchResultList& results =
		theApp->searchlist->GetSearchResults(m_searchID);

	int bestScore = -1;
	const CSearchFile* best = NULL;
	bool known = false;
	for (size_t i = 0; i < results.size(); ++i) {
		CSearchFile* const result = results[i];
		const int score = ScorePlaylistCandidate(track,
			result->GetFileName(), result->GetFileSize(),
			result->GetSourceCount());

		if (score < 0) {
			continue;
		}

		// Against the download queue, the shared files and the cancelled
		// list, as the search panel's own "Hide Known Files" does. A file
		// already downloading is not worth queueing twice, and one the
		// user cancelled was rejected on purpose.
		result->SetDownloadStatus();
		if (result->GetDownloadStatus() != CSearchFile::NEW) {
			known = true;
			continue;
		}

		if (score > bestScore) {
			bestScore = score;
			best = result;
		}
	}

	m_rows[m_current].alreadyHave = known;

	if (best != NULL) {
		// Copied, because the results are freed on the next line and the
		// user has not decided anything yet.
		m_rows[m_current].candidate = new CSearchFile(*best);
		m_rows[m_current].score = bestScore;
	}

	theApp->searchlist->RemoveResults(m_searchID);

	AddDebugLogLineN(logSearch, CFormat(
		"Playlist import: track %u took %ds, %u results, best score %d")
		% (unsigned)(m_current + 1) % m_elapsed
		% (unsigned)results.size() % bestScore);

	// The row is redrawn after the counter moves on, not before: while it
	// is still the current track UpdateRow() has nothing to call it but
	// "searching...", and a track with no candidate would keep that label
	// for the rest of the run.
	const size_t finished = m_current;
	++m_current;
	UpdateRow(finished);
	m_gauge->SetValue(static_cast<int>(m_current));

	StartNextSearch();
}


void CPlaylistImportDlg::OnSearchTimeout(wxTimerEvent& WXUNUSED(event))
{
	if (!m_running || !m_searchInFlight) {
		m_timeout.Stop();
		return;
	}

	++m_elapsed;

	const int budget = m_budget->GetValue();
	if (m_elapsed < budget) {
		// Just the count: something on screen has to move, or a run that
		// has stalled looks exactly like one that is working.
		SetStatus(CFormat(_("Searching %u of %u: %s (%ds of %ds)"))
			% (unsigned)(m_current + 1)
			% (unsigned)m_rows.size()
			% m_playlist.GetTrack(m_current).title
			% m_elapsed % budget);
		return;
	}

	m_timeout.Stop();

	// Stopping the search makes the network announce that it is over,
	// which arrives in OnSearchFinished() and queues the judging for the
	// next turn of the event loop. Doing it here and now instead saves
	// that turn; the queued one then finds the search already judged and
	// returns. Before that guard existed the two ran in sequence, and the
	// second was looking at whichever search had been started in the
	// meantime -- it threw those results away and skipped the track.
	theApp->searchlist->StopSearch(false);
	FinishCurrentSearch();
}


void CPlaylistImportDlg::OnStop(wxCommandEvent& WXUNUSED(event))
{
	if (!m_running) {
		return;
	}

	theApp->searchlist->StopSearch(false);
	theApp->searchlist->RemoveResults(m_searchID);
	StopImport(_("Stopped."));
}


void CPlaylistImportDlg::StopImport(const wxString& reason)
{
	m_timeout.Stop();
	m_running = false;
	m_searchInFlight = false;

	if (theApp->amuledlg && theApp->amuledlg->m_searchwnd) {
		theApp->amuledlg->m_searchwnd->SetPlaylistImport(NULL);
	}

	size_t found = 0;
	size_t known = 0;
	for (size_t i = 0; i < m_rows.size(); ++i) {
		if (m_rows[i].candidate != NULL) {
			++found;
		} else if (m_rows[i].alreadyHave) {
			++known;
		}
	}

	wxString summary = CFormat(_("%s %u of %u tracks have a lossless candidate."))
		% reason % (unsigned)found % (unsigned)m_rows.size();

	if (known > 0) {
		summary += " ";
		summary += (CFormat(wxPLURAL(
			"%u was skipped: aMule already has it.",
			"%u were skipped: aMule already has them.", (int)known))
			% (unsigned)known).GetString();
	}

	SetStatus(summary);

	// Rows that were waiting when the run stopped go back to saying so
	for (size_t i = 0; i < m_rows.size(); ++i) {
		UpdateRow(i);
	}

	// The sizes and source counts are in by now, so the columns holding
	// them can be measured for real rather than guessed at.
	FitColumns(true);

	UpdateButtons();
}


void CPlaylistImportDlg::OnDownload(wxCommandEvent& WXUNUSED(event))
{
	const uint32 category = static_cast<uint32>(m_category->GetSelection());

	size_t queued = 0;
	for (size_t i = 0; i < m_rows.size(); ++i) {
		CImportRow& row = m_rows[i];
		if ((row.candidate == NULL) || row.queued) {
			continue;
		}

		if (!IsRowChosen(i)) {
			continue;
		}

		CoreNotify_Search_Add_Download(row.candidate, category);
		row.queued = true;
		++queued;

		UpdateRow(i);
	}

	if (queued == 0) {
		SetStatus(_("Nothing was ticked, so nothing was queued."));
		return;
	}

	SetStatus(CFormat(wxPLURAL("%u track sent to the download queue.",
		"%u tracks sent to the download queue.", (int)queued)) % (unsigned)queued);
}


void CPlaylistImportDlg::OnCloseWindow(wxCloseEvent& event)
{
	if (m_running) {
		theApp->searchlist->StopSearch(false);
		theApp->searchlist->RemoveResults(m_searchID);
		StopImport(_("Closed."));
	}

	// Hidden rather than destroyed while the application is up: an import
	// costs the better part of an hour, and a window closed by accident
	// must not take its results with it. Only a real shutdown, which
	// cannot be vetoed, gets to tear it down.
	if (event.CanVeto()) {
		Hide();
		event.Veto();
	} else {
		event.Skip();
	}
}


void CPlaylistImportDlg::OnCloseButton(wxCommandEvent& WXUNUSED(event))
{
	Close();
}
#endif // CLIENT_GUI
// File_checked_for_headers
