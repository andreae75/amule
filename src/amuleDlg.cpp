//
// This file is part of the aMule Project.
//
// Copyright (c) 2003-2026 aMule Team ( https://amule-org.github.io )
// Copyright (c) 2002-2011 Merkur ( devs@emule-project.net / http://www.emule-project.net )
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

#include <wx/app.h>

#include <wx/archive.h>
#include <wx/config.h>				// Do_not_auto_remove (MacOS 10.3, wx 2.7)
#include <wx/confbase.h>			// Do_not_auto_remove (MacOS 10.3, wx 2.7)
#include <wx/html/htmlwin.h>
#include <wx/mimetype.h>			// Do_not_auto_remove (win32)
#include <wx/stattext.h>
#include <wx/stdpaths.h>
#include <wx/textfile.h>			// Do_not_auto_remove (win32)
#include <wx/tokenzr.h>
#include <wx/wfstream.h>
#include <wx/zipstrm.h>
#include <wx/sysopt.h>
#include <wx/wupdlock.h>			// Needed for wxWindowUpdateLocker
#include <wx/utils.h>				// Needed for wxFindWindowAtPoint
#include <wx/versioninfo.h>			// Needed for wxGetLibraryVersionInfo

#include <zlib.h>				// Needed for ZLIB_VERSION

#include <common/EventIDs.h>

#include "config.h"				// Needed for GITDATE, PACKAGE, VERSION
#include "amuleDlg.h"				// Interface declarations.

#include <common/Format.h>			// Needed for CFormat
#include "amule.h"				// Needed for theApp
#include "ChatWnd.h"				// Needed for CChatWnd
#include "SourceListCtrl.h"			// Needed for CSourceListCtrl
#include "DownloadListCtrl.h"			// Needed for CDownloadListCtrl
#include "DownloadQueue.h"			// Needed for CDownloadQueue
#include "KadDlg.h"				// Needed for CKadDlg
#include "KadRoutingWnd.h"			// Needed for CKadRoutingWnd
#include "Logger.h"
#include "MuleTrayIcon.h"
#include "muuli_wdr.h"				// Needed for ID_BUTTON*
#include "Preferences.h"			// Needed for CPreferences
#include "MuleTheme.h"				// Needed for MuleTheme::SetScheme
#include "DialogGeometry.h"			// Needed for MuleSizeDialog

// wxAuiManager comes in via amuleDlg.h, but framemanager.h only forward-
// declares the art provider; recolouring it needs the real class.
#include <wx/aui/dockart.h>
#include "PrefsUnifiedDlg.h"
#include "SearchDlg.h"				// Needed for CSearchDlg
#include "Server.h"				// Needed for CServer
#include "ServerConnect.h"			// Needed for CServerConnect
#include "ServerWnd.h"				// Needed for CServerWnd
#include "SharedFilesWnd.h"			// Needed for CSharedFilesWnd
#include "SharedFilePeersListCtrl.h"		// Needed for CSharedFilePeersListCtrl
#include "Statistics.h"				// Needed for theStats
#include "StatisticsDlg.h"			// Needed for CStatisticsDlg
#include "TerminationProcess.h"			// Needed for CTerminationProcess
#include "TransferWnd.h"			// Needed for CTransferWnd
#ifndef CLIENT_GUI
#include "PartFileConvertDlg.h"
#include "PlaylistImportDlg.h"		// Needed for CPlaylistImportDlg
#endif
#include "IPFilter.h"

#include <wx/artprov.h>		// Needed for wxArtProvider::GetIcon

#include "kademlia/kademlia/Kademlia.h"
#include "MuleVersion.h"			// Needed for GetMuleVersion()
#include <common/ClientVersion.h>	// Needed for AMULE_FORK_NAME

#ifdef ENABLE_IP2COUNTRY
#include "IP2Country.h"				// Needed for IP2Country
#endif

#ifdef __WXMAC__
#include "MacAppHelper.h"			// mac_set_accessory_mode
#endif

#ifdef __WINDOWS__
#include <wx/msw/wrapwin.h>
#include <commctrl.h>

namespace {

//! A toolbar that lets the colour scheme reach its labels.
//!
//! Every other control in the window takes a colour from
//! MuleTheme::ApplyToWindowTree(). The native toolbar takes the
//! background and drops the foreground on the floor: comctl32 paints the
//! button labels itself, in the system text colour, which on a light
//! Windows theme is near-black -- on a dark toolbar that is a row of
//! captions you cannot read.
//!
//! There is exactly one way in, and it is NM_CUSTOMDRAW: ask for
//! per-item notifications, fill in clrText, and return
//! TBCDRF_USECDCOLORS to say "use the colours I just gave you". The base
//! class is called first at both stages and its result folded in rather
//! than replaced, so whatever wx does with custom draw for its own
//! purposes keeps happening.
class CMuleToolBar : public wxToolBar
{
public:
	CMuleToolBar(wxWindow* parent, wxWindowID id, long style,
			const wxString& name)
		: wxToolBar(parent, id, wxDefaultPosition, wxDefaultSize,
			style, name)
	{ }

protected:
	virtual bool MSWOnNotify(int idCtrl, WXLPARAM lParam, WXLPARAM* result)
	{
		NMHDR* const hdr = reinterpret_cast<NMHDR*>(lParam);

		if ((hdr == NULL) || (hdr->code != NM_CUSTOMDRAW)
				|| !MuleTheme::IsDark()) {
			return wxToolBar::MSWOnNotify(idCtrl, lParam, result);
		}

		LPNMTBCUSTOMDRAW tbcd = reinterpret_cast<LPNMTBCUSTOMDRAW>(lParam);

		switch (tbcd->nmcd.dwDrawStage) {
			case CDDS_PREPAINT: {
				const bool handled =
					wxToolBar::MSWOnNotify(idCtrl, lParam, result);
				*result = (handled ? *result : CDRF_DODEFAULT)
					| CDRF_NOTIFYITEMDRAW;
				return true;
			}

			case CDDS_ITEMPREPAINT: {
				const bool handled =
					wxToolBar::MSWOnNotify(idCtrl, lParam, result);

				// A pressed, checked or hot-tracked button keeps the
				// pale blue fill Windows draws for it: TBCDRF_USECDCOLORS
				// reaches the text and nothing else. So on those buttons
				// the label follows the platform rather than the scheme
				// -- near-black, which is what that pale blue was
				// designed to carry. The scheme's own white on it is
				// unreadable, which is what setting clrTextHighlight
				// alone produced: comctl32 uses that field for hot
				// items, and takes clrText for a checked one.
				const UINT state = tbcd->nmcd.uItemState;
				const bool onNativeFill =
					(state & (CDIS_CHECKED | CDIS_SELECTED | CDIS_HOT)) != 0;

				const wxColour text = onNativeFill
					? wxSystemSettings::GetColour(wxSYS_COLOUR_BTNTEXT)
					: MuleTheme::GetColour(wxSYS_COLOUR_WINDOWTEXT);

				tbcd->clrText =
					RGB(text.Red(), text.Green(), text.Blue());
				tbcd->clrTextHighlight = tbcd->clrText;

				*result = (handled ? *result : CDRF_DODEFAULT)
					| TBCDRF_USECDCOLORS;
				return true;
			}

			default:
				return wxToolBar::MSWOnNotify(idCtrl, lParam, result);
		}
	}
};

} // namespace
#endif // __WINDOWS__

#ifdef ENABLE_IP2COUNTRY			// That's no bug. MSVC has ENABLE_IP2COUNTRY always on,
						// but dummy GeoIP.h turns ENABLE_IP2COUNTRY off again.
void CamuleDlg::IP2CountryDownloadFinished(uint32 result)
{
	m_IP2Country->DownloadFinished(result);
}

void CamuleDlg::EnableIP2Country()
{
	if (thePrefs::IsGeoIPEnabled()) {
		m_IP2Country->Enable();
	}
}

#else

void CamuleDlg::IP2CountryDownloadFinished(uint32){}
void CamuleDlg::EnableIP2Country(){}

#endif

wxBEGIN_EVENT_TABLE(CamuleDlg, wxFrame)

	EVT_TOOL(ID_BUTTONNETWORKS, CamuleDlg::OnToolBarButton)
	EVT_TOOL(ID_BUTTONSEARCH, CamuleDlg::OnToolBarButton)
	EVT_TOOL(ID_BUTTONDOWNLOADS, CamuleDlg::OnToolBarButton)
	EVT_TOOL(ID_BUTTONSHARED, CamuleDlg::OnToolBarButton)
	EVT_TOOL(ID_BUTTONMESSAGES, CamuleDlg::OnToolBarButton)
	EVT_TOOL(ID_BUTTONSTATISTICS, CamuleDlg::OnToolBarButton)
	EVT_TOOL(ID_ABOUT, CamuleDlg::OnAboutButton)

	EVT_TOOL(ID_BUTTONNEWPREFERENCES, CamuleDlg::OnPrefButton)
	EVT_TOOL(ID_BUTTONIMPORT, CamuleDlg::OnImportButton)

	EVT_TOOL(ID_BUTTONCONNECT, CamuleDlg::OnBnConnect)

	EVT_CLOSE(CamuleDlg::OnClose)
	EVT_ICONIZE(CamuleDlg::OnMinimize)
	EVT_SHOW(CamuleDlg::OnShow)

	EVT_BUTTON(ID_BUTTON_FAST, CamuleDlg::OnBnClickedFast)

	EVT_TIMER(ID_GUI_TIMER_EVENT, CamuleDlg::OnGUITimer)

	EVT_SIZE(CamuleDlg::OnMainGUISizeChange)

	EVT_KEY_UP(CamuleDlg::OnKeyPressed)

	EVT_MENU(wxID_EXIT, CamuleDlg::OnExit)

	// View menu: pane visibility toggles + layout reset.
	EVT_MENU_RANGE(MP_VIEW_PANE_FIRST, MP_VIEW_PANE_LAST, CamuleDlg::OnViewPane)
	EVT_MENU(MP_VIEW_RESET_LAYOUT, CamuleDlg::OnResetLayout)
	EVT_MENU(MP_IMPORT_PLAYLIST, CamuleDlg::OnImportPlaylist)

wxEND_EVENT_TABLE()

#ifndef wxCLOSE_BOX
	#define wxCLOSE_BOX 0
#endif

CamuleDlg::CamuleDlg(
	wxWindow* pParent,
	const wxString &title,
	wxPoint where,
	wxSize dlg_size)
:
wxFrame(
	pParent, -1, title, where, dlg_size,
	wxCAPTION|wxRESIZE_BORDER|wxSYSTEM_MENU|wxDIALOG_NO_PARENT|
	wxRESIZE_BORDER|wxMINIMIZE_BOX|wxMAXIMIZE_BOX|wxCLOSE_BOX,
	"aMule"),
m_activewnd(NULL),
m_transferwnd(NULL),
m_serverwnd(NULL),
m_sharedfileswnd(NULL),
m_searchwnd(NULL),
m_chatwnd(NULL),
m_statisticswnd(NULL),
m_kademliawnd(NULL),
m_prefsDialog(NULL),
m_playlistImportDlg(NULL),
m_srv_split_pos(0),
m_imagelist(16,16),
m_tblist(32,32),
m_auiHost(NULL),
m_prefsVisible(false),
m_wndToolbar(NULL),
m_wndTaskbarNotifier(NULL),
m_nActiveDialog(DT_NETWORKS_WND),
m_is_safe_state(false),
m_BlinkMessages(false),
m_CurrentBlinkBitmap(24),
m_last_iconizing(0),
m_skinFileName(),
m_clientSkinNames(CLIENT_SKIN_SIZE)
{
	// Before anything is constructed: every control below takes its
	// colours from the theme as it is built, and the list controls latch
	// their background in their own constructor. Setting the scheme
	// afterwards would only reach whatever repaints later.
	MuleTheme::SetScheme(static_cast<ColourScheme>(thePrefs::GetColourScheme()));

	// The caption sits outside the client area, so no amount of painting
	// reaches it -- it has to be asked for separately. Done again after
	// Show() below: DWM only redraws the frame when it next has reason
	// to, and a window that has never been mapped has no reason.
	MuleTheme::ApplyTitleBar(this);

	// Initialize skin names
	m_clientSkinNames[Client_Green_Smiley]            = "Transfer";
	m_clientSkinNames[Client_Red_Smiley]              = "Connecting";
	m_clientSkinNames[Client_Yellow_Smiley]           = "OnQueue";
	m_clientSkinNames[Client_Grey_Smiley]             = "A4AFNoNeededPartsQueueFull";
	m_clientSkinNames[Client_White_Smiley]            = "StatusUnknown";
	m_clientSkinNames[Client_ExtendedProtocol_Smiley] = "ExtendedProtocol";
	m_clientSkinNames[Client_SecIdent_Smiley]         = "SecIdent";
	m_clientSkinNames[Client_BadGuy_Smiley]           = "BadGuy";
	m_clientSkinNames[Client_CreditsGrey_Smiley]      = "CreditsGrey";
	m_clientSkinNames[Client_CreditsYellow_Smiley]    = "CreditsYellow";
	m_clientSkinNames[Client_Upload_Smiley]           = "Upload";
	m_clientSkinNames[Client_Friend_Smiley]           = "Friend";
	m_clientSkinNames[Client_eMule_Smiley]            = "eMule";
	m_clientSkinNames[Client_mlDonkey_Smiley]         = "mlDonkey";
	m_clientSkinNames[Client_eDonkeyHybrid_Smiley]    = "eDonkeyHybrid";
	m_clientSkinNames[Client_aMule_Smiley]            = "aMule";
	m_clientSkinNames[Client_lphant_Smiley]           = "lphant";
	m_clientSkinNames[Client_Shareaza_Smiley]         = "Shareaza";
	m_clientSkinNames[Client_xMule_Smiley]            = "xMule";
	m_clientSkinNames[Client_Unknown]                 = "Unknown";
	m_clientSkinNames[Client_InvalidRating_Smiley]    = "InvalidRatingOnFile";
	m_clientSkinNames[Client_PoorRating_Smiley]       = "PoorRatingOnFile";
	m_clientSkinNames[Client_GoodRating_Smiley]       = "GoodRatingOnFile";
	m_clientSkinNames[Client_FairRating_Smiley]       = "FairRatingOnFile";
	m_clientSkinNames[Client_ExcellentRating_Smiley]  = "ExcellentRatingOnFile";
	m_clientSkinNames[Client_CommentOnly_Smiley]      = "CommentOnly";
	m_clientSkinNames[Client_Encryption_Smiley]       = "Encrypted";

	// wxWidgets send idle events to ALL WINDOWS by default... *SIGH*
	wxIdleEvent::SetMode(wxIDLE_PROCESS_SPECIFIED);
	wxUpdateUIEvent::SetMode(wxUPDATE_UI_PROCESS_SPECIFIED);
	wxInitAllImageHandlers();
	Apply_Clients_Skin();

#ifdef __WINDOWS__
	wxSystemOptions::SetOption("msw.remap", 0);
#endif

#if !defined(__WXMAC__)
	// this crashes on Mac with wx 2.9.
	// On Windows the wxICON macro resolves the icon from the .rc
	// resource bundle (see amule.rc); elsewhere it would normally
	// expand to wxIcon(aMule_xpm), but the XPM tree is gone — we
	// route through CamuleArtProvider, which decodes the embedded
	// PNG bytes registered under the "amule:amule" art id.
#ifdef __WINDOWS__
	SetIcon(wxICON(aMule));
#else
	SetIcon(wxArtProvider::GetIcon("amule:amule"));
#endif
#endif

	srand(time(NULL));

	// Create new sizer and stuff a wxPanel in there.
	wxFlexGridSizer *s_main = new wxFlexGridSizer(1);
	s_main->AddGrowableCol(0);
	s_main->AddGrowableRow(0);

	wxPanel* p_cnt = new wxPanel(this, -1, wxDefaultPosition, wxDefaultSize);
	s_main->Add(p_cnt, wxSizerFlags().Expand().Expand());
	muleDlg(p_cnt, false, true);
	SetSizer(s_main, true);

	// Host panel for the dock layout. It takes over the slot the single
	// active view used to occupy, so the eD2k link bar and status bar
	// that sit below it in s_dlgcnt are untouched -- a wxAuiManager owns
	// the whole client area of the window it manages, and would
	// otherwise fight those for space.
	m_auiHost = new wxPanel(p_cnt, -1);
	contentSizer->Add(m_auiHost, wxSizerFlags(1).Expand());
	m_auiMgr.SetManagedWindow(m_auiHost);

	// wxAUI's art provider reads the system colours once, when it is
	// constructed, and it is wx's own code rather than the vendored
	// control -- so it never passes through MuleTheme and would leave a
	// band of light chrome around every pane. Push the palette in.
	if (wxAuiDockArt* art = m_auiMgr.GetArtProvider()) {
		const wxColour face = MuleTheme::GetColour(wxSYS_COLOUR_BTNFACE);
		const wxColour text = MuleTheme::GetColour(wxSYS_COLOUR_WINDOWTEXT);
		const wxColour edge = MuleTheme::GetColour(wxSYS_COLOUR_BTNSHADOW);
		const wxColour active = MuleTheme::GetColour(wxSYS_COLOUR_HIGHLIGHT);

		art->SetColour(wxAUI_DOCKART_BACKGROUND_COLOUR, face);
		art->SetColour(wxAUI_DOCKART_SASH_COLOUR, face);
		art->SetColour(wxAUI_DOCKART_BORDER_COLOUR, edge);
		art->SetColour(wxAUI_DOCKART_GRIPPER_COLOUR, face);
		art->SetColour(wxAUI_DOCKART_INACTIVE_CAPTION_COLOUR, edge);
		art->SetColour(wxAUI_DOCKART_INACTIVE_CAPTION_GRADIENT_COLOUR, edge);
		art->SetColour(wxAUI_DOCKART_INACTIVE_CAPTION_TEXT_COLOUR, text);
		art->SetColour(wxAUI_DOCKART_ACTIVE_CAPTION_COLOUR, active);
		art->SetColour(wxAUI_DOCKART_ACTIVE_CAPTION_GRADIENT_COLOUR, active);
		art->SetColour(wxAUI_DOCKART_ACTIVE_CAPTION_TEXT_COLOUR, text);
	}

	m_serverwnd = new CServerWnd(m_auiHost, m_srv_split_pos);
	AddLogLineN("");
	AddLogLineN(wxString(" - ") +
		wxString(CFormat(_("This is aMule %s based on eMule.")) % GetMuleVersion()));
	AddLogLineN(wxString("   ") +
		wxString(CFormat(_("Running on %s")) % wxGetOsDescription()));
	AddLogLineN(" - " +
		wxString(_("Visit https://github.com/amule-org/amule/releases/latest to check if a new version is available.")));
	AddLogLineN("");

#ifdef ENABLE_IP2COUNTRY
	m_GeoIPavailable = true;
	m_IP2Country = new CIP2Country(thePrefs::GetConfigDir());
#else
	m_GeoIPavailable = false;
#endif
	m_searchwnd = new CSearchDlg(m_auiHost);
	m_transferwnd = new CTransferWnd(m_auiHost);
	m_sharedfileswnd = new CSharedFilesWnd(m_auiHost);
	m_statisticswnd = new CStatisticsDlg(m_auiHost, theApp->m_statistics);
	m_chatwnd = new CChatWnd(m_auiHost);
	// Not a pane: the Kad view is a page of the networks notebook that
	// muleDlg() builds inside CServerWnd, not a sibling view.
	m_kademliawnd = CastChild("kadWnd", CKadDlg);
	m_kadroutingwnd = new CKadRoutingWnd(m_auiHost);

	// No Show(false) juggling any more -- pane visibility is the
	// manager's business from here on.
	CreateAuiPanes();

	// Create the GUI timer
	gui_timer=new wxTimer(this,ID_GUI_TIMER_EVENT);
	if (!gui_timer) {
		AddLogLineN(_("FATAL ERROR: Failed to create Timer"));
		exit(1);
	}

	// Set transfers as active window
	CreateViewMenu();
	Create_Toolbar(thePrefs::VerticalToolbar());
	SetActiveDialog(DT_TRANSFER_WND, m_transferwnd);
	m_wndToolbar->ToggleTool(ID_BUTTONDOWNLOADS, true );

	bool override_where = (where != wxDefaultPosition);
	bool override_size = (
		(dlg_size.x != DEFAULT_SIZE_X) ||
		(dlg_size.y != DEFAULT_SIZE_Y) );
	if (!LoadGUIPrefs(override_where, override_size)) {
		// Prefs not loaded for some reason, exit
		AddLogLineC("Error! Unable to load Preferences" );
		return;
	}

	// Prepare the dialog, sets the splitter-position (AFTER window size is set)
	m_transferwnd->Prepare();

	m_is_safe_state = true;

	// Init statistics stuff, better do it asap
	m_statisticswnd->Init();
	m_kademliawnd->Init();
	m_searchwnd->UpdateCatChoice();

	if (thePrefs::UseTrayIcon()) {
		CreateSystray();
	}

	// Everything the frame contains exists by now, which is what this
	// needs: it walks the tree and hands each control its colour. The
	// lists already have theirs -- they ask for every colour they paint
	// with -- but the panels, toolbar, labels and log pane around them
	// are stock wx controls that would otherwise stay platform-light.
	MuleTheme::ApplyToWindowTree(this);

	Show(true);

	// The frame now exists on screen, which is the first moment DWM has
	// any reason to redraw its caption. Setting the attribute before
	// that leaves it recorded but unpainted.
	MuleTheme::ApplyTitleBar(this);

	// Workaround for wxMSW: Create_Toolbar() above (and the Realize()
	// inside Apply_Toolbar_Skin) runs before the frame is mapped at
	// its final on-screen size. wxMSW's native toolbar control
	// measures whether labels fit at *that* moment to pick its display
	// mode (icon-only vs icon-with-label-below); with long-string
	// locales (it_IT, fr_FR, ...) on amulegui (one fewer button than
	// the monolithic GUI, so a slightly different total width) the
	// initial measurement decides icon-only and never recovers when
	// the frame later resizes to the saved/maximized geometry, leaving
	// the labels clipped. Re-realize the toolbar after Show(true) so
	// the mode is picked against the actual on-screen frame width.
	if (m_wndToolbar) {
		m_wndToolbar->Realize();
	}

	// Must we start minimized?
	if (thePrefs::GetStartMinimized()) {
		Iconize(true);
	}

	// Set shortcut keys
	wxAcceleratorEntry entries[] = {
		wxAcceleratorEntry(wxACCEL_CTRL, 'Q', wxID_EXIT)
	};

	SetAcceleratorTable(wxAcceleratorTable(itemsof(entries), entries));
	ShowED2KLinksHandler( thePrefs::GetFED2KLH() );

	wxNotebook* logs_notebook = CastChild( ID_SRVLOG_NOTEBOOK, wxNotebook);
	wxNotebook* networks_notebook = CastChild( ID_NETNOTEBOOK, wxNotebook);

	wxASSERT(logs_notebook->GetPageCount() == 4);
	wxASSERT(networks_notebook->GetPageCount() == 2);

	for (uint32 i = 0; i < logs_notebook->GetPageCount(); ++i) {
		m_logpages[i].page = logs_notebook->GetPage(i);
		m_logpages[i].name = logs_notebook->GetPageText(i);
	}

	for (uint32 i = 0; i < networks_notebook->GetPageCount(); ++i) {
		m_networkpages[i].page = networks_notebook->GetPage(i);
		m_networkpages[i].name = networks_notebook->GetPageText(i);
	}

	DoNetworkRearrange();
}


// Madcat - Sets Fast ED2K Links Handler on/off.
void CamuleDlg::ShowED2KLinksHandler( bool show )
{
	// Errorchecking in case the pointer becomes invalid ...
	if (s_fed2klh == NULL) {
		wxLogWarning("Unable to find Fast ED2K Links handler sizer! Hiding FED2KLH aborted.");
		return;
	}

	s_dlgcnt->Show( s_fed2klh, show );
	s_dlgcnt->Layout();
}

// Toogles ed2k link handler.
void CamuleDlg::ToogleED2KLinksHandler()
{
	// Errorchecking in case the pointer becomes invalid ...
	if (s_fed2klh == NULL) {
		wxLogWarning("Unable to find Fast ED2K Links handler sizer! Toogling FED2KLH aborted.");
		return;
	}
	ShowED2KLinksHandler(!s_dlgcnt->IsShown(s_fed2klh));
}

// Untranslated on purpose -- see the declaration in amuleDlg.h.
const wxString CamuleDlg::PaneName(DialogType type)
{
	switch (type) {
		case DT_TRANSFER_WND:	return wxT("transfers");
		case DT_NETWORKS_WND:	return wxT("networks");
		case DT_SEARCH_WND:	return wxT("search");
		case DT_SHARED_WND:	return wxT("shared");
		case DT_CHAT_WND:	return wxT("messages");
		case DT_STATS_WND:	return wxT("statistics");
		case DT_KADROUTING_WND:	return wxT("kadrouting");
		case DT_KAD_WND:	break;	// no pane
	}
	return wxEmptyString;
}


const wxString CamuleDlg::PaneCaption(DialogType type)
{
	switch (type) {
		case DT_TRANSFER_WND:	return _("Transfers");
		case DT_NETWORKS_WND:	return _("Networks");
		case DT_SEARCH_WND:	return _("Searches");
		case DT_SHARED_WND:	return _("Shared Files");
		case DT_CHAT_WND:	return _("Messages");
		case DT_STATS_WND:	return _("Statistics");
		case DT_KADROUTING_WND:	return _("Kad Routing Table");
		case DT_KAD_WND:	break;	// no pane
	}
	return wxEmptyString;
}


wxWindow* CamuleDlg::PaneWindow(DialogType type) const
{
	switch (type) {
		case DT_TRANSFER_WND:	return m_transferwnd;
		case DT_NETWORKS_WND:	return m_serverwnd;
		case DT_SEARCH_WND:	return m_searchwnd;
		case DT_SHARED_WND:	return m_sharedfileswnd;
		case DT_CHAT_WND:	return m_chatwnd;
		case DT_STATS_WND:	return m_statisticswnd;
		case DT_KADROUTING_WND:	return m_kadroutingwnd;
		case DT_KAD_WND:	break;	// lives in the networks notebook
	}
	return NULL;
}


void CamuleDlg::CreateAuiPanes()
{
	// Transfers is the centre pane: it is what the app opens on and the
	// one view that always wants the most room. wxAUI requires exactly
	// one centre pane, and it cannot be closed -- which conveniently
	// guarantees the layout can never end up completely empty.
	m_auiMgr.AddPane(m_transferwnd,
		wxAuiPaneInfo()
			.Name(PaneName(DT_TRANSFER_WND))
			.Caption(PaneCaption(DT_TRANSFER_WND))
			.CenterPane()
			.Show());

	// Everything else is dockable, floatable and closable. They start
	// hidden so first launch looks exactly like the old single-view
	// shell -- the toolbar reveals one at a time, as before. The gain is
	// that once revealed a pane can be dragged beside Transfers, or torn
	// off onto a second monitor, and it stays there.
	struct { DialogType type; int dir; } layout[] = {
		{ DT_NETWORKS_WND, wxAUI_DOCK_LEFT   },
		{ DT_SEARCH_WND,   wxAUI_DOCK_TOP    },
		{ DT_SHARED_WND,   wxAUI_DOCK_BOTTOM },
		{ DT_CHAT_WND,     wxAUI_DOCK_RIGHT  },
		{ DT_STATS_WND,    wxAUI_DOCK_RIGHT  },
		{ DT_KADROUTING_WND, wxAUI_DOCK_BOTTOM },
	};

	// Generous default extents: these views are all wide tables, and a
	// pane that first appears 100px tall reads as broken.
	const wxSize best(DEFAULT_SIZE_X * 2 / 3, DEFAULT_SIZE_Y * 2 / 3);

	for (size_t i = 0; i < WXSIZEOF(layout); ++i) {
		wxWindow* win = PaneWindow(layout[i].type);
		if (!win) {
			continue;
		}
		m_auiMgr.AddPane(win,
			wxAuiPaneInfo()
				.Name(PaneName(layout[i].type))
				.Caption(PaneCaption(layout[i].type))
				.Direction(layout[i].dir)
				.BestSize(best)
				.MinSize(160, 120)
				.Floatable(true)
				.Dockable(true)
				.MaximizeButton(true)
				.Hide());
	}

	m_auiMgr.Update();
}


// A closed pane has to be reachable again, and a layout dragged into a
// corner has to be recoverable -- otherwise "close" is a trap. aMule had
// no menu bar at all, so this adds a minimal one carrying just those two
// affordances.
void CamuleDlg::CreateViewMenu()
{
	wxMenu* viewMenu = new wxMenu;

	// Runs to the last DialogType rather than to a hand-picked one: the
	// types that have no pane are skipped just below, so adding a view
	// never means remembering to move this bound.
	for (int t = DT_TRANSFER_WND; t <= DT_KADROUTING_WND; ++t) {
		const DialogType type = static_cast<DialogType>(t);
		if (!PaneWindow(type)) {
			continue;
		}
		viewMenu->AppendCheckItem(MP_VIEW_PANE_FIRST + t, PaneCaption(type));
	}

	viewMenu->AppendSeparator();
	viewMenu->Append(MP_VIEW_RESET_LAYOUT, _("&Reset Layout"));

	wxMenu* toolsMenu = new wxMenu;
	toolsMenu->Append(MP_IMPORT_PLAYLIST, _("&Import a playlist..."));

	wxMenuBar* bar = new wxMenuBar;
	bar->Append(viewMenu, _("&View"));
	bar->Append(toolsMenu, _("&Tools"));
	SetMenuBar(bar);

	SyncViewMenu();
}


void CamuleDlg::SyncViewMenu()
{
	wxMenuBar* bar = GetMenuBar();
	if (!bar) {
		return;
	}

	for (int t = DT_TRANSFER_WND; t <= DT_KADROUTING_WND; ++t) {
		const DialogType type = static_cast<DialogType>(t);
		wxWindow* win = PaneWindow(type);
		if (!win) {
			continue;
		}
		wxMenuItem* item = bar->FindItem(MP_VIEW_PANE_FIRST + t);
		if (!item) {
			continue;
		}
		wxAuiPaneInfo& pane = m_auiMgr.GetPane(win);
		item->Check(pane.IsOk() && pane.IsShown());
		// The centre pane cannot be closed, so its entry is a permanent
		// tick rather than a control that silently does nothing.
		if (type == DT_TRANSFER_WND) {
			item->Enable(false);
		}
	}
}


void CamuleDlg::OnViewPane(wxCommandEvent& ev)
{
	const int t = ev.GetId() - MP_VIEW_PANE_FIRST;
	if (t < DT_TRANSFER_WND || t > DT_KADROUTING_WND) {
		return;
	}

	wxWindow* win = PaneWindow(static_cast<DialogType>(t));
	if (!win) {
		return;
	}

	wxAuiPaneInfo& pane = m_auiMgr.GetPane(win);
	if (!pane.IsOk()) {
		return;
	}

	pane.Show(ev.IsChecked());
	m_auiMgr.Update();
	SyncViewMenu();

	// The routing table view is only refreshed while visible, so a pane
	// just revealed would otherwise sit blank until the next timer tick.
	if (t == DT_KADROUTING_WND && ev.IsChecked()) {
		m_kadroutingwnd->UpdateSnapshot();
	}
}


void CamuleDlg::OnResetLayout(wxCommandEvent& WXUNUSED(ev))
{
	ApplyDefaultPerspective();
}


void CamuleDlg::RevealPane(DialogType type)
{
	wxWindow* win = PaneWindow(type);
	if (!win) {
		return;
	}

	wxAuiPaneInfo& pane = m_auiMgr.GetPane(win);
	if (!pane.IsOk()) {
		return;
	}

	// Shown and raised, not toggled: this is for code that wants a view in
	// front of the user, and a pane that was already open must not be sent
	// away by the very thing meant to bring it forward.
	if (!pane.IsShown()) {
		pane.Show(true);
	}
	if (pane.IsFloating() && (pane.frame != NULL)) {
		pane.frame->Raise();
	}

	m_auiMgr.Update();
	SyncViewMenu();
}


void CamuleDlg::OnImportPlaylist(wxCommandEvent& WXUNUSED(ev))
{
	// One window, kept alive once opened: an import takes the better part
	// of an hour and its results are worth coming back to, so closing it
	// hides it (see CPlaylistImportDlg::OnCloseWindow).
	if (m_playlistImportDlg == NULL) {
		m_playlistImportDlg = new CPlaylistImportDlg(this);
	}

	m_playlistImportDlg->Show();
	m_playlistImportDlg->Raise();
}


void CamuleDlg::ApplyDefaultPerspective()
{
	for (int t = DT_TRANSFER_WND; t <= DT_KADROUTING_WND; ++t) {
		const DialogType type = static_cast<DialogType>(t);
		wxWindow* win = PaneWindow(type);
		if (!win) {
			continue;
		}
		wxAuiPaneInfo& pane = m_auiMgr.GetPane(win);
		if (!pane.IsOk()) {
			continue;
		}
		// Dock() also clears the floating state, so a pane the user
		// tore off comes home rather than staying loose.
		pane.Dock();
		pane.Show(type == DT_TRANSFER_WND);
	}
	m_auiMgr.Update();
	SyncViewMenu();
}


void CamuleDlg::SetActiveDialog(DialogType type, wxWindow* dlg)
{
	m_nActiveDialog = type;

	if ( type == DT_TRANSFER_WND ) {
		if (thePrefs::ShowCatTabInfos()) {
			m_transferwnd->UpdateCatTabTitles();
		}
	}

	if (!dlg) {
		dlg = PaneWindow(type);
	}
	if (!dlg) {
		return;
	}

	wxAuiPaneInfo& pane = m_auiMgr.GetPane(dlg);
	if (pane.IsOk()) {
		// Reveal rather than swap: any other pane the user has docked
		// stays exactly where they put it.
		if (!pane.IsShown()) {
			pane.Show();
			m_auiMgr.Update();
			SyncViewMenu();
		}
	}

	m_activewnd = dlg;

	// Since we might be suspending redrawing while hiding the dialog
	// we have to refresh it once it is visible again
	dlg->Refresh( true );
	dlg->SetFocus();

	if ( type == DT_SHARED_WND ) {
		// set up splitter now that window sizes are defined
		m_sharedfileswnd->Prepare();
	}
}


bool CamuleDlg::IsDialogVisible( DialogType dlg )
{
	if (!m_is_safe_state) {
		return false;
	}

	wxWindow* win = PaneWindow(dlg);
	if (!win) {
		// DT_KAD_WND and friends have no pane; fall back to the old
		// "is it the active one" test.
		return m_nActiveDialog == dlg;
	}

	wxAuiPaneInfo& pane = m_auiMgr.GetPane(win);
	return pane.IsOk() && pane.IsShown();
}


void CamuleDlg::UpdateTrayIcon(int percent)
{
	// set trayicon-icon
	if(!theApp->IsConnected()) {
		m_wndTaskbarNotifier->SetTrayIcon(TRAY_ICON_DISCONNECTED, percent);
	} else {
		if(theApp->IsConnectedED2K() && theApp->serverconnect->IsLowID()) {
			m_wndTaskbarNotifier->SetTrayIcon(TRAY_ICON_LOWID, percent);
		} else {
			m_wndTaskbarNotifier->SetTrayIcon(TRAY_ICON_HIGHID, percent);
		}
	}
}


void CamuleDlg::CreateSystray()
{
	wxCHECK_RET(m_wndTaskbarNotifier == NULL,
		"Systray already created");

	m_wndTaskbarNotifier = new CMuleTrayIcon();
	// This will effectively show the Tray Icon.
	UpdateTrayIcon(0);
}


void CamuleDlg::RemoveSystray()
{
	delete m_wndTaskbarNotifier;
	m_wndTaskbarNotifier = NULL;
}


void CamuleDlg::OnToolBarButton(wxCommandEvent& ev)
{
	static int lastbutton = ID_BUTTONDOWNLOADS;

	// Kry - just if the GUI is ready for it
	if ( m_is_safe_state ) {

		// Rehide the handler if needed
		if ( lastbutton == ID_BUTTONSEARCH && !thePrefs::GetFED2KLH() ) {
			if (ev.GetId() != ID_BUTTONSEARCH) {
				ShowED2KLinksHandler( false );
			} else {
				// Toogle ED2K handler.
				ToogleED2KLinksHandler();
			}
		}

		if ( lastbutton != ev.GetId() ) {
			switch ( ev.GetId() ) {
				case ID_BUTTONNETWORKS:
					SetActiveDialog(DT_NETWORKS_WND, m_serverwnd);
					// Set serverlist splitter position
					CastChild( "SrvSplitterWnd", wxSplitterWindow )->SetSashPosition(m_srv_split_pos, true);
					break;

				case ID_BUTTONSEARCH:
					// The search dialog should always display the handler
					if ( !thePrefs::GetFED2KLH() )
						ShowED2KLinksHandler( true );

					SetActiveDialog(DT_SEARCH_WND, m_searchwnd);
					break;

				case ID_BUTTONDOWNLOADS:
					SetActiveDialog(DT_TRANSFER_WND, m_transferwnd);
					// Prepare the dialog, sets the splitter-position
					m_transferwnd->Prepare();
					break;

				case ID_BUTTONSHARED:
					SetActiveDialog(DT_SHARED_WND, m_sharedfileswnd);
					break;

				case ID_BUTTONMESSAGES:
					m_BlinkMessages = false;
					SetActiveDialog(DT_CHAT_WND, m_chatwnd);
					break;

				case ID_BUTTONSTATISTICS:
					SetActiveDialog(DT_STATS_WND, m_statisticswnd);
					break;

				// This shouldn't happen, but just in case
				default:
					AddLogLineC("Unknown button triggered CamuleApp::OnToolBarButton()." );
					break;
			}
		}

		m_wndToolbar->ToggleTool(lastbutton, lastbutton == ev.GetId() );
		lastbutton = ev.GetId();
	}
}


// The About box used to be a wxMessageBox: its text could not be selected,
// let alone copied. A version banner nobody can paste into a bug report is
// decoration, so this is a real dialog -- read-only, selectable, with a
// Copy button that takes the whole thing.
namespace {

class CAboutDialog : public wxDialog
{
public:
	CAboutDialog(wxWindow* parent, const wxString& text)
		: wxDialog(parent, wxID_ANY, _("About aMule"), wxDefaultPosition,
			wxDefaultSize, wxDEFAULT_DIALOG_STYLE | wxRESIZE_BORDER)
	{
		wxBoxSizer* sizer = new wxBoxSizer(wxVERTICAL);

		// wxTE_DONTWRAP: the build block is a table of aligned
		// "label: value" lines, and wrapping it turns it into soup.
		wxTextCtrl* body = new wxTextCtrl(this, wxID_ANY, text,
			wxDefaultPosition, wxDefaultSize,
			wxTE_MULTILINE | wxTE_READONLY | wxTE_DONTWRAP);
		sizer->Add(body, 1, wxALL | wxEXPAND, 8);

		wxBoxSizer* buttons = new wxBoxSizer(wxHORIZONTAL);
		wxButton* copy = new wxButton(this, wxID_COPY);
		buttons->Add(copy, 0, wxRIGHT, 8);
		buttons->AddStretchSpacer();
		buttons->Add(new wxButton(this, wxID_OK), 0);
		sizer->Add(buttons, 0, wxLEFT | wxRIGHT | wxBOTTOM | wxEXPAND, 8);

		SetSizer(sizer);

		copy->Bind(wxEVT_BUTTON, [text](wxCommandEvent& WXUNUSED(evt)) {
			theApp->CopyTextToClipboard(text);
		});

		// Built after the main frame handed out its colours, so it has
		// to ask for them itself.
		MuleTheme::ApplyToWindowTree(this);

		// No floor: the body is a text control and scrolls, so there is
		// nothing here that clipping would hide. Opens where and how the
		// preferences do -- one rule, in DialogGeometry.h.
		MuleSizeDialog(this);
	}
};

} // namespace


wxString CamuleDlg::GetBuildInfo() const
{
	wxString info;

	// GetMuleVersion() already spells out the fork tag, the wx toolkit
	// and its compile-time version, Boost, and the snapshot date -- the
	// one string the startup banner and --version have always printed.
	info << _("Version") << ":\n";
	info << "  " << theApp->GetFullMuleVersion() << "\n";

	// Compile-time versus run-time wx. These two diverge more often than
	// anyone expects -- a system upgrade is enough -- and the mismatch
	// explains bugs that look impossible from the source alone.
	info << "  wxWidgets: " << wxVERSION_STRING
		<< " (" << _("built against") << "), "
		<< wxGetLibraryVersionInfo().GetVersionString() << " (" << _("running") << ")\n";

#ifdef __VERSION__
	info << "  " << _("Compiler") << ": " << __VERSION__ << "\n";
#endif
	info << "  zlib: " << ZLIB_VERSION << "\n";
	info << "  " << _("Built") << ": " << __DATE__ << " " << __TIME__ << "\n";

	info << "\n" << _("Paths") << ":\n";
	info << "  " << _("Configuration") << ": " << thePrefs::GetConfigDir() << "\n";
	info << "  " << _("Temporary files") << ": " << thePrefs::GetTempDir().GetPrintable() << "\n";
	info << "  " << _("Incoming files") << ": " << thePrefs::GetIncomingDir().GetPrintable() << "\n";

	info << "\n  " << _("Operating system") << ": " << wxGetOsDescription() << "\n";

	return info;
}


void CamuleDlg::OnAboutButton(wxCommandEvent& WXUNUSED(ev))
{
	wxString msg = " ";
#ifdef CLIENT_GUI
	msg << _("aMule remote control ") << VERSION;
#else
	msg << "aMule " << VERSION;
#endif
	msg << " ";
#ifdef GITDATE
	msg << _("Snapshot:") << "\n " << GITDATE;
#endif
	// Fork identity, on its own line right under the upstream version
	// this build is based on. Display path only: it never goes out on
	// the wire, see ClientVersion.h.
	msg << "\n" << AMULE_FORK_NAME " " AMULE_FORK_VERSION;
	msg << "\n\n" << _("'All-Platform' p2p client based on eMule \n\n") <<
		_("Website: https://amule-org.github.io \n") <<
		_("Forum: https://github.com/amule-org/amule/discussions \n") <<
		_("Documentation: https://amule-org.github.io/docs \n") <<
		_("Issues: https://github.com/amule-org/amule/issues \n\n") <<
		_("Copyright (c) 2003-2026 aMule Team \n\n") <<
		_("Part of aMule is based on \n") <<
		_("Kademlia: Peer-to-peer routing based on the XOR metric.\n") <<
		_(" Copyright (c) 2002-2011 Petar Maymounkov ( petar@maymounkov.org )\n") <<
		_("https://pdos.csail.mit.edu/~petar/papers/maymounkov-kademlia-lncs.pdf\n");

	msg << "\n" << GetBuildInfo();

	if (m_is_safe_state) {
		CAboutDialog(this, msg).ShowModal();
	}
}


void CamuleDlg::OnPrefButton(wxCommandEvent& WXUNUSED(ev))
{
	if (m_is_safe_state) {
		if (m_prefsDialog == NULL) {
			m_prefsDialog = new PrefsUnifiedDlg(this);
		}

		m_prefsDialog->TransferToWindow();
		m_prefsDialog->Show(true);
		m_prefsDialog->Raise();
	}
}


void CamuleDlg::OnImportButton(wxCommandEvent& WXUNUSED(ev))
{
#ifndef CLIENT_GUI
	if (m_is_safe_state) {
		CPartFileConvertDlg::ShowGUI(NULL);
	}
#endif
}


CamuleDlg::~CamuleDlg()
{
	// Must happen while the managed panel and its panes are still
	// alive: wxAuiManager keeps raw pointers to them and detaches on
	// UnInit(). Leaving it to ~wxAuiManager would run after wxFrame has
	// already destroyed the children, i.e. after those pointers went
	// stale.
	m_auiMgr.UnInit();

	theApp->amuledlg = NULL;

#ifdef ENABLE_IP2COUNTRY
	delete m_IP2Country;
#endif

	AddLogLineN(_("aMule dialog destroyed"));
}


void CamuleDlg::OnBnConnect(wxCommandEvent& WXUNUSED(evt))
{

	bool disconnect = (theApp->IsConnectedED2K() || theApp->serverconnect->IsConnecting())
						#ifdef CLIENT_GUI
						|| theApp->IsConnectedKad()		// there's no Kad running state atm
						#else
						|| (Kademlia::CKademlia::IsRunning())
						#endif
						;
	if (thePrefs::GetNetworkED2K()) {
		if (disconnect) {
			//disconnect if currently connected
			if (theApp->serverconnect->IsConnecting()) {
				theApp->serverconnect->StopConnectionTry();
			} else {
				theApp->serverconnect->Disconnect();
			}
		} else {
			//connect if not currently connected
			AddLogLineC(_("Connecting"));
			theApp->serverconnect->ConnectToAnyServer();
		}
	} else {
		wxASSERT(!theApp->IsConnectedED2K());
	}

	// Connect Kad also
	if (thePrefs::GetNetworkKademlia()) {
		if( disconnect ) {
			theApp->StopKad();
		} else {
			theApp->StartKad();
		}
	} else {
		#ifndef CLIENT_GUI
			wxASSERT(!Kademlia::CKademlia::IsRunning());
		#endif
	}

	ShowConnectionState();
}


void CamuleDlg::ResetLog(int id)
{
	wxTextCtrl* ct = CastByID(id, m_serverwnd, wxTextCtrl);
	wxCHECK_RET(ct, "Resetting unknown log");

	ct->Clear();

	if (id == ID_LOGVIEW) {
		// Also clear the log line
		wxStaticText* text = CastChild("infoLabel", wxStaticText);
		text->SetLabel("");
		text->GetParent()->Layout();
	}
}


void CamuleDlg::AddLogLine(const wxString& line)
{
	bool addtostatusbar = line[0] == '!';
	wxString bufferline = line.Mid(1);

	// Add the message to the log-view
	wxTextCtrl* ct = CastByID( ID_LOGVIEW, m_serverwnd, wxTextCtrl );
	if ( ct ) {
		// Bold critical log-lines
		// Works in Windows too thanks to wxTE_RICH2 style in muuli
		wxTextAttr style = ct->GetDefaultStyle();
		wxFont font = style.GetFont();
		font.SetWeight(addtostatusbar ? wxFONTWEIGHT_BOLD : wxFONTWEIGHT_NORMAL);
		style.SetFont(font);
		style.SetFontSize(8);
		ct->SetDefaultStyle(style);
		ct->AppendText(bufferline);
		ct->ShowPosition( ct->GetLastPosition() - 1 );
	}


	// Set the status-bar if the event warrents it
	if ( addtostatusbar ) {
		// Escape "&"s, which would otherwise not show up
		bufferline.Replace( "&", "&&" );
		wxStaticText* text = CastChild( "infoLabel", wxStaticText );
		// Only show the first line if multiple lines
		text->SetLabel( bufferline.BeforeFirst( '\n' ) );
		text->SetToolTip( bufferline );
		text->GetParent()->Layout();
	}

}


void CamuleDlg::AddServerMessageLine(wxString& message)
{
	wxTextCtrl* cv= CastByID( ID_SERVERINFO, m_serverwnd, wxTextCtrl );
	if(cv) {
		if (message.Length() > 500) {
			cv->AppendText(message.Left(500) + "\n");
		} else {
			cv->AppendText(message + "\n");
		}
		cv->ShowPosition(cv->GetLastPosition()-1);
	}
}


void CamuleDlg::ShowConnectionState(bool skinChanged)
{
	static wxImageList status_arrows(16,16,true,0);
	if (!status_arrows.GetImageCount()) {
		// Generate the image list (This is only done once)
		for (int t = 0; t < 7; ++t) {
			status_arrows.Add(connImages(t));
		}
	}

	m_serverwnd->UpdateED2KInfo();
	m_serverwnd->UpdateKadInfo();


	////////////////////////////////////////////////////////////
	// Determine the status of the networks
	//
	enum ED2KState { ED2KOff = 0, ED2KLowID = 1, ED2KConnecting = 2, ED2KHighID = 3, ED2KUndef = -1 };
	enum EKadState { EKadOff = 4, EKadFW = 5, EKadConnecting = 5, EKadOK = 6, EKadUndef = -1 };

	ED2KState ed2kState = ED2KOff;
	EKadState kadState  = EKadOff;

	////////////////////////////////////////////////////////////
	// Update the label on the status-bar and determine
	// the states of the two networks.
	//
	wxString msgED2K;
	if (theApp->IsConnectedED2K()) {
		CServer* server = theApp->serverconnect->GetCurrentServer();
		if (server) {
			msgED2K = CFormat("eD2k: %s") % server->GetListName();
		}

		if (theApp->serverconnect->IsLowID()) {
			ed2kState = ED2KLowID;
		} else {
			ed2kState = ED2KHighID;
		}
	} else if (theApp->serverconnect->IsConnecting()) {
		msgED2K = _("eD2k: Connecting");

		ed2kState = ED2KConnecting;
	} else if (thePrefs::GetNetworkED2K()) {
		msgED2K = _("eD2k: Disconnected");
	}

	wxString msgKad;
	if (theApp->IsConnectedKad()) {
		if (theApp->IsFirewalledKad()) {
			msgKad = _("Kad: Firewalled");

			kadState = EKadFW;
		} else {
			msgKad = _("Kad: Connected");

			kadState = EKadOK;
		}
	} else if (theApp->IsKadRunning()) {
		msgKad = _("Kad: Connecting");

		kadState = EKadConnecting;
	} else if (thePrefs::GetNetworkKademlia()) {
		msgKad = _("Kad: Off");
	}

	wxStaticText* connLabel = CastChild( "connLabel", wxStaticText );
	{ wxCHECK_RET(connLabel, "'connLabel' widget not found"); }

	wxString labelMsg;
	if (msgED2K.Length() && msgKad.Length()) {
		labelMsg = msgED2K + " | " + msgKad;
	} else {
		labelMsg = msgED2K + msgKad;
	}

	connLabel->SetLabel(labelMsg);
	connLabel->GetParent()->Layout();


	////////////////////////////////////////////////////////////
	// Update the connect/disconnect/cancel button.
	//
	enum EConnState {
		ECS_Unknown,
		ECS_Connected,
		ECS_Connecting,
		ECS_Disconnected
	};

	static EConnState s_oldState = ECS_Unknown;
	EConnState currentState = ECS_Disconnected;

	if (theApp->serverconnect->IsConnecting() ||
			(theApp->IsKadRunning() && !theApp->IsConnectedKad())) {
		currentState = ECS_Connecting;
	} else if (theApp->IsConnected()) {
		currentState = ECS_Connected;
	} else {
		currentState = ECS_Disconnected;
	}

	if ( (true == skinChanged) || (currentState != s_oldState) ) {
		wxWindowUpdateLocker freezer(m_wndToolbar);

		wxToolBarToolBase* toolbarTool = m_wndToolbar->FindById(ID_BUTTONCONNECT);

		int bitmapIdx = 0;
		switch (currentState) {
			case ECS_Connecting:
				toolbarTool->SetLabel(_("Cancel"));
				toolbarTool->SetShortHelp(_("Stop the current connection attempts"));
				bitmapIdx = 2;
				break;

			case ECS_Connected:
				toolbarTool->SetLabel(_("Disconnect"));
				toolbarTool->SetShortHelp(_("Disconnect from the currently connected networks"));
				bitmapIdx = 1;
				break;

			default:
				toolbarTool->SetLabel(_("Connect"));
				toolbarTool->SetShortHelp(_("Connect to the currently enabled networks"));
				bitmapIdx = 0;
		}

		// wxToolBarToolBase::SetNormalBitmap only updates the C++ tool
		// data; on wxMSW the native control keeps showing the previous
		// bitmap from its cached image list until the next full
		// Realize(). The toolbar-level SetToolNormalBitmap() pushes the
		// new bitmap into the native image list immediately, so the
		// connect-state transition paints atomically with the new
		// bitmap on the next redraw — without forcing a re-layout that
		// would disrupt a vertical toolbar's orientation measurement.
		// Same pattern as SetMessagesTool() just below. wxCocoa keeps
		// the tool path because SetToolNormalBitmap isn't fully wired
		// on the OS X NSToolbar backend. (#800)
#ifdef __WXCOCOA__
		toolbarTool->SetNormalBitmap(m_tblist.GetBitmap(bitmapIdx));
#else
		m_wndToolbar->SetToolNormalBitmap(ID_BUTTONCONNECT, m_tblist.GetBitmap(bitmapIdx));
#endif

		m_wndToolbar->EnableTool(ID_BUTTONCONNECT, (thePrefs::GetNetworkED2K() || thePrefs::GetNetworkKademlia()) && theApp->ipfilter->IsReady());

		s_oldState = currentState;
	}


	////////////////////////////////////////////////////////////
	// Update the globe-icon in the lower-right corner.
	// (only if connection state has changed)
	//
	static ED2KState s_ED2KOldState = ED2KUndef;
	static EKadState s_EKadOldState = EKadUndef;
	if (ed2kState != s_ED2KOldState || kadState != s_EKadOldState) {
		s_ED2KOldState = ed2kState;
		s_EKadOldState = kadState;
		wxStaticBitmap* connBitmap = CastChild( "connImage", wxStaticBitmap );
		wxCHECK_RET(connBitmap, "'connImage' widget not found");

		wxBitmap statusIcon = connBitmap->GetBitmap();
		// Sanity check - otherwise there's a crash here if aMule runs out of resources
		if (statusIcon.GetRefData() == NULL) {
			return;
		}

		wxMemoryDC bitmapDC(statusIcon);

		status_arrows.Draw(kadState, bitmapDC, 0, 0, wxIMAGELIST_DRAW_TRANSPARENT);
		status_arrows.Draw(ed2kState, bitmapDC, 0, 0, wxIMAGELIST_DRAW_TRANSPARENT);

		connBitmap->SetBitmap(statusIcon);
	}
}


void CamuleDlg::ShowUserCount(const wxString& info)
{
	wxStaticText* label = CastChild( "userLabel", wxStaticText );

	// Update Kad tab
	m_serverwnd->UpdateKadInfo();

	label->SetLabel(info);
	label->GetParent()->Layout();
}


void CamuleDlg::ShowTransferRate()
{
	float kBpsUp = theStats::GetUploadRate() / 1024.0;
	float kBpsDown = theStats::GetDownloadRate() / 1024.0;
	float MBpsUp = kBpsUp / 1024.0;
	float MBpsDown = kBpsDown / 1024.0;
	bool showMBpsUp = (MBpsUp >= 1);
	bool showMBpsDown = (MBpsDown >= 1);
	wxString buffer;
	if( thePrefs::ShowOverhead() )
	{
		buffer = CFormat(_("Up: %.1f%s (%.1f) | Down: %.1f%s (%.1f)"))
				 % (showMBpsUp ? MBpsUp : kBpsUp) % (showMBpsUp ? _(" MB/s") : ((kBpsUp > 0) ? _(" kB/s") : "")) % (theStats::GetUpOverheadRate() / 1024.0)
				 % (showMBpsDown ? MBpsDown : kBpsDown) % (showMBpsDown ? _(" MB/s") : ((kBpsDown > 0) ? _(" kB/s") : "")) % (theStats::GetDownOverheadRate() / 1024.0);
	} else {
		buffer = CFormat(_("Up: %.1f%s | Down: %.1f%s"))
				 % (showMBpsUp ? MBpsUp : kBpsUp) % (showMBpsUp ? _(" MB/s") : ((kBpsUp > 0) ? _(" kB/s") : ""))
				 % (showMBpsDown ? MBpsDown : kBpsDown) % (showMBpsDown ? _(" MB/s") : ((kBpsDown > 0) ? _(" kB/s") : ""));
	}
	buffer.Truncate(50); // Max size 50

	wxStaticText* label = CastChild( "speedLabel", wxStaticText );
	label->SetLabel(buffer);
	label->GetParent()->Layout();

	// Show upload/download speed in title
	if (thePrefs::GetShowRatesOnTitle()) {
		wxString UpDownSpeed = CFormat("Up: %.1f%s | Down: %.1f%s")
						   % (showMBpsUp ? MBpsUp : kBpsUp) % (showMBpsUp ? _(" MB/s") : ((kBpsUp > 0) ? _(" kB/s") : ""))
						   % (showMBpsDown ? MBpsDown : kBpsDown) % (showMBpsDown ? _(" MB/s") : ((kBpsDown > 0) ? _(" kB/s") : ""));
		if (thePrefs::GetShowRatesOnTitle() == 1) {
			SetTitle(theApp->m_FrameTitle + " -- " + UpDownSpeed);
		} else {
			SetTitle(UpDownSpeed + " -- " + theApp->m_FrameTitle);
		}
	}

	wxASSERT((m_wndTaskbarNotifier != NULL) == thePrefs::UseTrayIcon());
	if (m_wndTaskbarNotifier) {
		// set trayicon-icon
		int percentDown = (int)ceil((kBpsDown*100) / thePrefs::GetMaxGraphDownloadRate());
		UpdateTrayIcon( ( percentDown > 100 ) ? 100 : percentDown);

		wxString buffer2;
		if ( theApp->IsConnected() ) {
			buffer2 = CFormat(_("aMule (%s | Connected)")) % buffer;
		} else {
			buffer2 = CFormat(_("aMule (%s | Disconnected)")) % buffer;
		}
		m_wndTaskbarNotifier->SetTrayToolTip(buffer2);
	}

	wxStaticBitmap* bmp = CastChild( "transferImg", wxStaticBitmap );
	bmp->SetBitmap(dlStatusImages((kBpsUp>0.01 ? 2 : 0) + (kBpsDown>0.01 ? 1 : 0)));
}

void CamuleDlg::DlgShutDown()
{
	// Are we already shutting down or still on init?
	if ( m_is_safe_state == false ) {
		return;
	}

	// we are going DOWN
	m_is_safe_state = false;

	// Stop the GUI Timer
	delete gui_timer;
	m_transferwnd->downloadlistctrl->DeleteAllItems();

	// We want to delete the systray too!
	RemoveSystray();
}

void CamuleDlg::OnClose(wxCloseEvent& evt)
{
	// The tray icon is the only recovery surface for a window hidden
	// via the close button on every platform: Linux/Windows use the
	// NSStatusItem-equivalent to bring the window back, and on macOS
	// the matching path drops the Dock icon (accessory mode) while
	// hidden, so the Dock is no longer a fallback either.
	bool hideOnClose = thePrefs::HideOnClose() && thePrefs::UseTrayIcon();
	// Quit menus (Cmd+Q, Dock right-click → Quit, tray-icon Exit) all
	// either pass force=true to Close() (CanVeto()==false) or set the
	// app's IsQuitting() flag from OnQueryEndSession. Either signal
	// bypasses the hide-on-close branch so HideOnClose only governs
	// the red close-button gesture itself.
	if (hideOnClose && evt.CanVeto() && !theApp->IsQuitting()) {
		Show(false);
		evt.Veto();
		return;
	}

	// This will be here till the core close is != app close
	if (evt.CanVeto() && thePrefs::IsConfirmExitEnabled() ) {
		if (wxNO == wxMessageBox(wxString(CFormat(_("Do you really want to exit %s?")) % theApp->GetMuleAppName()),
				wxString(_("Exit confirmation")), wxYES_NO | wxNO_DEFAULT, this)) {
			evt.Veto();
			// User canceled the quit. Clear the IsQuitting flag so a
			// subsequent close-button click respects HideOnClose
			// again (the flag was set by tray-Exit / Dock-Quit but
			// the operation didn't go through).
			theApp->ResetQuitting();
			return;
		}
	}

	SaveGUIPrefs();

	Enable(false);
	Show(false);

	theApp->ShutDown(evt);
}


void CamuleDlg::OnBnClickedFast(wxCommandEvent& WXUNUSED(evt))
{
	wxTextCtrl* ctl = CastChild( "FastEd2kLinks", wxTextCtrl );

	wxArrayString links;
	for ( int i = 0; i < ctl->GetNumberOfLines(); i++ ) {
		wxString strlink = ctl->GetLineText(i);
		strlink.Trim(true);
		strlink.Trim(false);
		if ( !strlink.IsEmpty() ) {
			links.Add(strlink);
		}
	}

	ctl->SetValue("");

	theApp->downloadqueue->AddLinks(links, m_transferwnd->downloadlistctrl->GetCategory());
}


// Formerly known as LoadRazorPrefs()
bool CamuleDlg::LoadGUIPrefs(bool override_pos, bool override_size)
{
	// Create a config base for loading razor preferences
	wxConfigBase *config = wxConfigBase::Get();
	// If config haven't been created exit without loading
	if (config == NULL) {
		return false;
	}

	// The section where to save in in file
	wxString section = "/Razor_Preferences/";

	// Get window size and position
	int x1 = config->Read(section + "MAIN_X_POS", -1);
	int y1 = config->Read(section + "MAIN_Y_POS", -1);
	int x2 = config->Read(section + "MAIN_X_SIZE", -1);
	int y2 = config->Read(section + "MAIN_Y_SIZE", -1);

	int maximized = config->Read(section + "Maximized", 01);

	// Kry - Random usable pos for m_srv_split_pos
	m_srv_split_pos = config->Read(section + "SRV_SPLITTER_POS", 463l);
	if (!override_size) {
		if (x2 > 0 && y2 > 0) {
			SetSize(x2, y2);
		} else {
#ifndef __WXGTK__
			// Probably first run.
			Maximize();
#endif
		}
	}

	if (!override_pos) {
		// If x1 and y1 != -1 Redefine location
		if(x1 != -1 && y1 != -1) {
			wxRect display = wxGetClientDisplayRect();
			if (x1 <= display.GetRightTop().x && y1 <= display.GetRightBottom().y) {
				Move(x1, y1);
			} else {
				// It's offscreen... so let's not.
			}
		}
	}

	if (!override_size && !override_pos && maximized) {
		Maximize();
	}

	// Dock layout. The key carries a version suffix: a perspective
	// string records panes by name, so once a pane is added, dropped or
	// renamed an older string would restore a layout missing the new
	// panes with no way to tell. Bumping the suffix retires every stale
	// string at once and falls back to the default layout.
	wxString perspective = config->Read(section + "AuiPerspectiveV2", wxEmptyString);
	if (!perspective.IsEmpty()) {
		m_auiMgr.LoadPerspective(perspective, false);
	}
	// Update() even without a saved perspective: it commits the default
	// panes built in CreateAuiPanes().
	m_auiMgr.Update();
	SyncViewMenu();

	return true;
}


bool CamuleDlg::SaveGUIPrefs()
{
	/* Razor 1a - Modif by MikaelB
	   Save client size and position */

	// Create a config base for saving razor preferences
	wxConfigBase *config = wxConfigBase::Get();
	// If config haven't been created exit without saving
	if (config == NULL) {
		return false;
	}
	// The section where to save in in file
	wxString section = "/Razor_Preferences/";

	if (!IsIconized()) {
		// Main window location and size
		int x1, y1, x2, y2;
		GetPosition(&x1, &y1);
		GetSize(&x2, &y2);

		// Saving window size and position
		config->Write(section+"MAIN_X_POS", (long) x1);
		config->Write(section+"MAIN_Y_POS", (long) y1);

		config->Write(section+"MAIN_X_SIZE", (long) x2);
		config->Write(section+"MAIN_Y_SIZE", (long) y2);

		config->Write(section+"Maximized", (long) (IsMaximized() ? 1 : 0));
	}

	// Saving sash position of splitter in server window
	config->Write(section+"SRV_SPLITTER_POS", (long) m_srv_split_pos);

	// Dock layout -- see the matching read in LoadGUIPrefs for why the
	// key is versioned.
	config->Write(section+"AuiPerspectiveV2", m_auiMgr.SavePerspective());

	config->Flush(true);

	/* End modif */

	return true;
}


void CamuleDlg::OnShow(wxShowEvent& evt)
{
	// When the window becomes visible the iconized state is
	// effectively cleared — Iconize(false) on a non-iconized
	// window doesn't fire wxIconizeEvent on every platform, so
	// IsTrayLogicallyIconized() would otherwise stay sticky from
	// a previous minimize-to-tray cycle.
	if (evt.IsShown()) {
		m_iconized_logical = false;
	}
#ifdef WITH_LIBAYATANA_APPINDICATOR
	// SNI tray menus are static between rebuilds, so the
	// "Show aMule"/"Hide aMule" entry's label can drift out of sync
	// when the window is hidden via paths that don't go through
	// CMuleTrayIcon::DoShowHide (close-button HideOnClose,
	// minimize-to-tray, programmatic Show(false) via the tray
	// menu's hide-and-restore). Re-tracking visibility here keeps
	// the menu honest across every entry point.
	if (m_wndTaskbarNotifier) {
		m_wndTaskbarNotifier->RebuildMenu();
	}
#endif
	evt.Skip();
}

void CamuleDlg::OnMinimize(wxIconizeEvent& evt)
{
	// Snapshot the iconize state straight from the event — wxFrame's
	// IsIconized() is unreliable on wxGTK during the minimize-button
	// transition, so consumers that need to know if the window is
	// iconized (tray menu label, DoShowHide branch decision) read
	// IsTrayLogicallyIconized() instead.
	m_iconized_logical = evt.IsIconized();

#ifdef WITH_LIBAYATANA_APPINDICATOR
	// SNI tray menu is built once and held; iconize doesn't fire
	// EVT_SHOW so OnShow's RebuildMenu() doesn't run. Push the
	// refresh from here so the "Show aMule"/"Hide aMule" label
	// follows iconize transitions too.
	if (m_wndTaskbarNotifier) {
		m_wndTaskbarNotifier->RebuildMenu();
	}
#endif
// Evil Hack: check if the mouse is inside the window. Linux only —
// the heuristic filters spurious iconize events from window-manager
// state changes (workspace switches, etc.). On macOS it can return
// NULL during the yellow-button minimize transition itself, which
// would silently skip the hide-to-tray branch entirely.
#if !defined(__WINDOWS__) && !defined(__WXMAC__)
	if (wxFindWindowAtPoint(wxGetMousePosition()))
#endif
	{
		if (m_prefsDialog && m_prefsDialog->IsShown()) {
			// Veto.
		} else {
			if (m_wndTaskbarNotifier && thePrefs::DoMinToTray()) {
				if (evt.IsIconized()) {
#ifdef __WXMAC__
					// Drop NSApp's activation policy to Accessory
					// before hiding — that removes the Dock icon
					// (and any in-flight miniaturize-to-Dock target),
					// so the yellow button doesn't leave a Dock
					// thumbnail. Tray icon stays as the only
					// recovery surface; Show(true) from the tray's
					// DoShowHide restores both the Dock icon and the
					// window.
					mac_set_accessory_mode(true);
#endif
					Show(false);
				} else {
					Show(true);
				}
			}
			else {
				evt.Skip();
			}
		}
	}
}

void CamuleDlg::OnGUITimer(wxTimerEvent& WXUNUSED(evt))
{
	// Former TimerProc section

	static uint32	msPrev1, msPrev5;

	uint32			msCur = theStats::GetUptimeMillis();

	// can this actually happen under wxwin ?
	if (!SafeState()) {
		return;
	}

#ifndef CLIENT_GUI
	static uint32 msPrevGraph, msPrevStats;
	int msGraphUpdate = thePrefs::GetTrafficOMeterInterval() * 1000;
	if ((msGraphUpdate > 0)  && ((msCur / msGraphUpdate) > (msPrevGraph / msGraphUpdate))) {
		// trying to get the graph shifts evenly spaced after a change in the update period
		msPrevGraph = msCur;

		GraphUpdateInfo update = theApp->m_statistics->GetPointsForUpdate();

		m_statisticswnd->UpdateStatGraphs(theStats::GetPeakConnections(), update);
		m_kademliawnd->UpdateGraph(update);
	}

	int sStatsUpdate = thePrefs::GetStatsInterval();
	if ((sStatsUpdate > 0) && ((int)(msCur - msPrevStats) > sStatsUpdate*1000)) {
		if (m_statisticswnd->IsShownOnScreen()) {
			msPrevStats = msCur;
			m_statisticswnd->ShowStatistics();
		}
	}
#endif

	if (msCur-msPrev5 > 5000) {  // every 5 seconds
		msPrev5 = msCur;
		ShowTransferRate();
		// Ask the pane, not the "active" window: under the dock layout
		// Transfers can be on screen while the user works in another
		// pane, and its category tabs still need refreshing.
		if (thePrefs::ShowCatTabInfos() && IsDialogVisible(DT_TRANSFER_WND)) {
			m_transferwnd->UpdateCatTabTitles();
		}
		// Only when the pane is on screen: a snapshot of the routing
		// table is cheap, but not free, and nobody is watching it.
		if (IsDialogVisible(DT_KADROUTING_WND)) {
			m_kadroutingwnd->UpdateSnapshot();
		}
		if (thePrefs::AutoSortDownload()) {
			m_transferwnd->downloadlistctrl->SortList();
			m_transferwnd->clientlistctrl->SortList();
			m_sharedfileswnd->peerslistctrl->SortList();
		}
		m_kademliawnd->UpdateNodeCount(CStatistics::GetKadNodes());
	}

	if (msCur-msPrev1 > 1000) {  // every second
		msPrev1 = msCur;
		if (m_CurrentBlinkBitmap == 12) {
			m_CurrentBlinkBitmap = 7;
			SetMessagesTool();
		} else {
			if (m_BlinkMessages) {
				m_CurrentBlinkBitmap = 12;
				SetMessagesTool();
			}
		}

	}
}


void CamuleDlg::SetMessagesTool()
{
	wxWindowUpdateLocker freezer(m_wndToolbar);
#ifdef __WXCOCOA__
	m_wndToolbar->FindById(ID_BUTTONMESSAGES)->SetNormalBitmap(m_tblist.GetBitmap(m_CurrentBlinkBitmap));
#else
	m_wndToolbar->SetToolNormalBitmap(ID_BUTTONMESSAGES, m_tblist.GetBitmap(m_CurrentBlinkBitmap));
#endif
}

void CamuleDlg::LaunchUrl( const wxString& url )
{
	wxString cmd;

	cmd = thePrefs::GetBrowser();
	wxString tmp = url;
	// Pipes cause problems, so escape them
	tmp.Replace( "|", "%7C" );

	if ( !cmd.IsEmpty() ) {
		if (!cmd.Replace("%s", tmp)) {
			// No %s found, just append the url
			cmd += " " + tmp;
		}

		CTerminationProcess *p = new CTerminationProcess(cmd);
		if (wxExecute(cmd, wxEXEC_ASYNC, p)) {
			AddLogLineN(_("Launch Command: ") + cmd);
			return;
		} else {
			delete p;
		}
	} else {
		wxLaunchDefaultBrowser(tmp);
		return;
	}
	// Unable to execute browser. But this error message doesn't make sense,
	// cosidering that you _can't_ set the browser executable path... =/
	wxLogError("Unable to launch browser. Please set correct browser executable path in Preferences.");
}


bool CamuleDlg::Check_and_Init_Skin()
{
	bool ret = true;
	wxString skinFileName(thePrefs::GetSkin());

	if (skinFileName.IsEmpty() || skinFileName.IsSameAs(_("- default -"))) {
		return false;
	}

	wxString userDir(JoinPaths(thePrefs::GetConfigDir(), "skins") + wxFileName::GetPathSeparator());

	wxStandardPathsBase &spb(wxStandardPaths::Get());
#ifdef __WINDOWS__
	// Windows portable layout: amule.exe lives in bin\ and installable
	// data (skins, ...) in ..\share\amule\.  wx returns the exe directory
	// for both GetPluginsDir() and GetDataDir() on Windows, so relocate
	// to the FHS-style path the installer actually populates.  Has to
	// match the Preferences enumeration above (Preferences.cpp::TransferToWindow)
	// or the dropdown would offer a skin we can't load.  (#783)
	wxString dataDir(JoinPaths(JoinPaths(spb.GetDataDir(), ".."), "share"));
	dataDir = JoinPaths(dataDir, "amule");
#elif defined(__WXMAC__)
		wxString dataDir(spb.GetDataDir());
#else
	wxString dataDir(spb.GetDataDir().BeforeLast('/') + "/amule");
#endif
	wxString systemDir(JoinPaths(dataDir,"skins") + wxFileName::GetPathSeparator());


	skinFileName.Replace("User:", userDir );
	skinFileName.Replace("System:", systemDir );

	m_skinFileName.Assign(skinFileName);
	if (!m_skinFileName.FileExists()) {
		AddLogLineC(CFormat(
			_("Skin directory '%s' does not exist")) %
			skinFileName );
		ret = false;
	} else if (!m_skinFileName.IsFileReadable()) {
		AddLogLineC(CFormat(
			_("WARNING: Unable to open skin file '%s' for read")) %
			skinFileName);
		ret = false;
	}

	wxFFileInputStream in(m_skinFileName.GetFullPath());
	wxZipInputStream zip(in);
	wxZipEntry *entry;

	while ((entry = zip.GetNextEntry()) != NULL) {
		wxZipEntry*& current = cat[entry->GetInternalName()];
		delete current;
		current = entry;
	}

	return ret;
}


void CamuleDlg::Add_Skin_Icon(
	const wxString &iconName,
	const wxBitmap &stdIcon,
	bool useSkins)
{
	wxImage new_image;
	if (useSkins) {
		wxFFileInputStream in(m_skinFileName.GetFullPath());
		wxZipInputStream zip(in);

		ZipCatalog::iterator it = cat.find(wxZipEntry::GetInternalName(iconName + ".png"));
		if ( it != cat.end() ) {
			zip.OpenEntry(*it->second);
			if ( !new_image.LoadFile(zip,wxBITMAP_TYPE_PNG) ) {
				AddLogLineN("Warning: Error loading icon for " +
						iconName);
				useSkins = false;
			}
		}else {
				AddLogLineN("Warning: Can't load icon for " +
						iconName);
				useSkins = false;
		}

	}

	wxBitmap bmp(useSkins ? new_image : stdIcon);
	if (iconName.StartsWith("Client_")) {
		m_imagelist.Add(bmp);
	} else if (iconName.StartsWith("Toolbar_")) {
		m_tblist.Add(bmp);
	}
}


void CamuleDlg::Apply_Clients_Skin()
{
	bool useSkins = Check_and_Init_Skin();

	// Clear the client image list
	m_imagelist.RemoveAll();

	// Add the images to the image list
	for (int i = 0; i < CLIENT_SKIN_SIZE; ++i) {
		Add_Skin_Icon("Client_" + m_clientSkinNames[i],
			clientImages(i), useSkins);
	}
}


void CamuleDlg::Apply_Toolbar_Skin(wxToolBar *wndToolbar)
{
	bool useSkins = Check_and_Init_Skin();


	// Clear the toolbar image list
	m_tblist.RemoveAll();

	// Add the images to the image list
	Add_Skin_Icon("Toolbar_Connect",    connButImg(0),      useSkins);
	Add_Skin_Icon("Toolbar_Disconnect", connButImg(1),      useSkins);
	Add_Skin_Icon("Toolbar_Connecting", connButImg(2),      useSkins);
	Add_Skin_Icon("Toolbar_Network",    amuleDlgImages(20), useSkins);
	Add_Skin_Icon("Toolbar_Transfers",  amuleDlgImages(21), useSkins);
	Add_Skin_Icon("Toolbar_Search",     amuleDlgImages(22), useSkins);
	Add_Skin_Icon("Toolbar_Shared",     amuleDlgImages(23), useSkins);
	Add_Skin_Icon("Toolbar_Messages",   amuleDlgImages(24), useSkins);
	Add_Skin_Icon("Toolbar_Stats",      amuleDlgImages(25), useSkins);
	Add_Skin_Icon("Toolbar_Prefs",      amuleDlgImages(26), useSkins);
	Add_Skin_Icon("Toolbar_Import",     amuleDlgImages(32), useSkins);
	Add_Skin_Icon("Toolbar_About",      amuleDlgImages(29), useSkins);
	Add_Skin_Icon("Toolbar_Blink",	 amuleDlgImages(33), useSkins);

	// Build aMule toolbar
	wndToolbar->SetMargins(0, 0);

	// Placeholder. Gets updated by ShowConnectionState
	wndToolbar->AddTool(ID_BUTTONCONNECT, "...", m_tblist.GetBitmap(0));

	wndToolbar->AddSeparator();
	wndToolbar->AddTool(ID_BUTTONNETWORKS, _("Networks"), m_tblist.GetBitmap(3), wxNullBitmap, wxITEM_CHECK, _("Networks Window"));
	wndToolbar->AddTool(ID_BUTTONSEARCH, _("Searches"), m_tblist.GetBitmap(5), wxNullBitmap, wxITEM_CHECK, _("Searches Window"));
	wndToolbar->AddTool(ID_BUTTONDOWNLOADS, _("Downloads"), m_tblist.GetBitmap(4), wxNullBitmap, wxITEM_CHECK, _("Downloads Window"));
	wndToolbar->AddTool(ID_BUTTONSHARED, _("Shared files"), m_tblist.GetBitmap(6), wxNullBitmap, wxITEM_CHECK, _("Shared Files Window"));
	wndToolbar->AddTool(ID_BUTTONMESSAGES, _("Messages"), m_tblist.GetBitmap(7), wxNullBitmap, wxITEM_CHECK, _("Messages Window"));
	wndToolbar->AddTool(ID_BUTTONSTATISTICS, _("Statistics"), m_tblist.GetBitmap(8), wxNullBitmap, wxITEM_CHECK, _("Statistics Graph Window"));
	wndToolbar->AddSeparator();
	wndToolbar->AddTool(ID_BUTTONNEWPREFERENCES, _("Preferences"), m_tblist.GetBitmap(9), wxNullBitmap, wxITEM_NORMAL, _("Preferences Settings Window"));
#ifndef CLIENT_GUI
	wndToolbar->AddTool(ID_BUTTONIMPORT, _("Import"), m_tblist.GetBitmap(10), wxNullBitmap, wxITEM_NORMAL, _("The partfile importer tool"));
#endif
	wndToolbar->AddTool(ID_ABOUT, _("About"), m_tblist.GetBitmap(11), wxNullBitmap, wxITEM_NORMAL, _("About/Help"));

	wndToolbar->ToggleTool(ID_BUTTONDOWNLOADS, true);

	// Needed for non-GTK platforms, where the
	// items don't get added immediately.
	wndToolbar->Realize();

	// Updates the "Connect" button, and so on.
	ShowConnectionState(true);
}


#ifdef __WINDOWS__
wxToolBar* CamuleDlg::OnCreateToolBar(long style, wxWindowID id,
	const wxString& name)
{
	return new CMuleToolBar(this, id, style, name);
}
#endif


void CamuleDlg::Create_Toolbar(bool orientation)
{
	Freeze();
	// Create ToolBar from the one designed by wxDesigner (BigBob)
	wxToolBar *current = GetToolBar();

	wxASSERT(current == m_wndToolbar);

	if (current) {
		bool oldorientation = ((current->GetWindowStyle() & wxTB_VERTICAL) == wxTB_VERTICAL);
		if (oldorientation != orientation) {
			current->Destroy();
			SetToolBar(NULL); // Remove old one if present
			m_wndToolbar = NULL;
		} else {
			current->ClearTools();
		}
	}

	if (!m_wndToolbar) {
		m_wndToolbar = CreateToolBar((orientation ? wxTB_VERTICAL : wxTB_HORIZONTAL) |
					      int(wxNO_BORDER) | wxTB_TEXT | wxTB_FLAT |
					      wxCLIP_CHILDREN | wxTB_NODIVIDER);

		m_wndToolbar->SetToolBitmapSize(wxSize(32, 32));
	}

	Apply_Toolbar_Skin(m_wndToolbar);

	// The toolbar is rebuilt from scratch whenever its orientation
	// changes, so a colour pushed into the old one does not carry over.
	MuleTheme::ApplyToWindowTree(m_wndToolbar);

	Thaw();

#ifdef __WXMSW__
	// wxMSW's native toolbar control measures itself once, at the
	// moment AddTool / Realize is called inside Apply_Toolbar_Skin.
	// When Create_Toolbar runs from the preferences-OK path (vertical
	// orientation toggle), the frame is at its current settled size
	// but the new toolbar's internal measurement races against the
	// outer sizer's pending re-layout — the toolbar ends up rendered
	// at the wrong width and doesn't resize on its own until something
	// (e.g. a ShowConnectionState update from an incoming connection)
	// forces a paint. Defer Realize + Layout to the next event loop
	// iteration so the toolbar measures against the post-layout
	// geometry. (#800)
	CallAfter([this]() {
		if (m_wndToolbar) {
			m_wndToolbar->Realize();
			if (GetSizer()) {
				GetSizer()->Layout();
			}
		}
	});
#endif
}


void CamuleDlg::OnMainGUISizeChange(wxSizeEvent& evt)
{
	wxFrame::OnSize(evt);
	if (m_transferwnd && m_transferwnd->clientlistctrl) {
		// Transfer window's splitter set again if it's hidden.
		if (!m_transferwnd->clientlistctrl->GetShowing()) {
			int height = m_transferwnd->clientlistctrl->GetSize().GetHeight();
			wxSplitterWindow* splitter =
				CastChild("splitterWnd", wxSplitterWindow);
			height += splitter->GetWindow1()->GetSize().GetHeight();
			splitter->SetSashPosition( height );
		}
	}
}


void CamuleDlg::OnKeyPressed(wxKeyEvent& event)
{
	if (event.GetKeyCode() == WXK_F1) {
		// Ctrl/Alt/Shift must not be pressed, to avoid
		// conflicts with other (global) shortcuts.
		if (!event.HasModifiers() && !event.ShiftDown()) {
			LaunchUrl("https://amule-org.github.io/docs");
			return;
		}
	}

	event.Skip();
}


void CamuleDlg::OnExit(wxCommandEvent& WXUNUSED(evt))
{
	Close(true);
}

void CamuleDlg::DoNetworkRearrange()
{
#if !defined(__WXOSX_COCOA__)
	// in Mac OS with wxWidgets >= 3.0 and COCOA the following seems to cause problems
	// (window is not refreshed after changes in network settings)
	wxWindowUpdateLocker freezer(this);
#endif

	wxToolBarToolBase* toolbarTool = m_wndToolbar->FindById(ID_BUTTONNETWORKS);

	// set the log windows
	wxNotebook* logs_notebook = CastChild( ID_SRVLOG_NOTEBOOK, wxNotebook);

	while (logs_notebook->GetPageCount() > 1) {
		logs_notebook->RemovePage(logs_notebook->GetPageCount() - 1);
	}

	if (thePrefs::GetNetworkED2K()) {
#ifndef CLIENT_GUI
		logs_notebook->AddPage(m_logpages[1].page, m_logpages[1].name);
#endif
		logs_notebook->AddPage(m_logpages[2].page, m_logpages[2].name);
	}

	if (thePrefs::GetNetworkKademlia()) {
		logs_notebook->AddPage(m_logpages[3].page, m_logpages[3].name);
	}

	// Set the main window.
	// If we have both networks active, activate a notebook to select between them.
	// If only one is active, show the window directly without a surrounding one tab notebook.

	// States:
	// 1: ED2K only
	// 2: Kad only
	// 3: both (in Notebook)

	static uint8 currentState = 3;		// on startup we have both enabled
	uint8 newState;
	if (thePrefs::GetNetworkED2K() && thePrefs::GetNetworkKademlia()) {
		newState = 3;
		toolbarTool->SetLabel(_("Networks"));
	}
	else if (thePrefs::GetNetworkED2K()) {
		newState = 1;
		toolbarTool->SetLabel(_("eD2k network"));
	}
	else {			// Kad only or no network
		newState = 2;	// no network makes no sense anyway, so just show Kad there
		toolbarTool->SetLabel(thePrefs::GetNetworkKademlia() ? _("Kad network") : _("No network"));
	}

	if (newState != currentState) {
		wxNotebook* networks_notebook = CastChild(ID_NETNOTEBOOK, wxNotebook);
		// First hide all windows
		networks_notebook->Show(false);
		m_networkpages[0].page->Show(false);
		m_networkpages[1].page->Show(false);
		m_networknotebooksizer->Clear();

		wxWindow* replacement = NULL;

		// Move both pages into the notebook if they aren't already there.
		if (currentState == 1) {	// ED2K
			m_networkpages[0].page->Reparent(networks_notebook);
			networks_notebook->InsertPage(0, m_networkpages[0].page, m_networkpages[0].name);
		} else if (currentState == 2) {	// Kad
			m_networkpages[1].page->Reparent(networks_notebook);
			networks_notebook->AddPage(m_networkpages[1].page, m_networkpages[1].name);
		}

		// Now both pages are in the notebook. If we want to show one of them outside, move it back out again.
		// Windows that are part of a notebook can't be reparented.
		if (newState == 3) {
			// Since we messed with the notebook, we now have to show both pages, one after the other.
			// Otherwise GTK gets confused and shows the first tab only.
			// (So much for "platform independent".)
			networks_notebook->SetSelection(1);
			m_networkpages[1].page->Show();
			networks_notebook->SetSelection(0);
			m_networkpages[0].page->Show();
			replacement = networks_notebook;
		} else if (newState == 1) {
			replacement = m_networkpages[0].page;
			networks_notebook->RemovePage(0);
		} else {
			replacement = m_networkpages[1].page;
			networks_notebook->RemovePage(1);
		}

		replacement->Reparent(m_networknotebooksizer->GetContainingWindow());
		replacement->Show();
		m_networknotebooksizer->Add(replacement, wxSizerFlags(1).Expand().CenterVertical().Border(wxTOP, 5));
		m_networknotebooksizer->Layout();
		currentState = newState;
	}

	// Tool bar

	m_wndToolbar->EnableTool(ID_BUTTONNETWORKS, (thePrefs::GetNetworkED2K() || thePrefs::GetNetworkKademlia()));
	m_wndToolbar->EnableTool(ID_BUTTONCONNECT, (thePrefs::GetNetworkED2K() || thePrefs::GetNetworkKademlia()) && theApp->ipfilter->IsReady());

	ShowConnectionState();	// status in the bottom right
	m_searchwnd->FixSearchTypes();
}

// File_checked_for_headers
