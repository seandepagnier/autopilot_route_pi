/******************************************************************************
 *
 * Project:  OpenCPN
 * Purpose:  autopilot_route Plugin
 * Author:   Sean D'Epagnier
 *
 ***************************************************************************
 *   Copyright (C) 2018 by Sean D'Epagnier                                 *
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 3 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 *   This program is distributed in the hope that it will be useful,       *
 *   but WITHOUT ANY WARRANTY; without even the implied warranty of        *
 *   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the         *
 *   GNU General Public License for more details.                          *
 *                                                                         *
 *   You should have received a copy of the GNU General Public License     *
 *   along with this program; if not, write to the                         *
 *   Free Software Foundation, Inc.,                                       *
 *   51 Franklin Street, Fifth Floor, Boston, MA 02110-1301,  USA.         *
 ***************************************************************************
 */

#include "PreferencesDialog.h"

static void ApplyFontRecursive(wxWindow *win, const wxFont &font)
{
    win->SetFont(font);
    wxWindowList &children = win->GetChildren();
    for (wxWindowList::iterator it = children.begin(); it != children.end(); ++it)
        ApplyFontRecursive(*it, font);
}

PreferencesDialog::PreferencesDialog(wxWindow *parent, autopilot_route_pi &pi)
    : PreferencesDialogBase(parent), m_pi(pi)
{
    // Use OpenCPN's (dpi / Android scaled) dialog font for every control
    wxFont *pFont = OCPNGetFont(_T("Dialog"), 0);
    if (pFont && pFont->IsOk())
        ApplyFontRecursive(this, *pFont);

#ifdef APR_CUSTOM_TITLEBAR
    AddTitleBar();
#endif

    FitToScreen();
}

// Same result as the Cancel button: discard changes and close
void PreferencesDialog::CloseDialog()
{
    if (IsModal())
        EndModal(wxID_CANCEL);
    else
        Hide();
}

#ifdef APR_CUSTOM_TITLEBAR
// A title strip across the top of the dialog: drag it to move the dialog,
// tap the X at its right end to close it.
void PreferencesDialog::AddTitleBar()
{
    wxSizer *content = GetSizer();
    if (!content)
        return;

    // Light bar, dark text: wxQt may ignore a static text's foreground colour
    // and draw it with the (dark) default, so a dark bar is unreadable.
    const wxColour barBg(205, 205, 205), barFg(*wxBLACK);
    int pad = wxMax(4, GetCharHeight() / 3);

    m_titleBar = new wxPanel(this, wxID_ANY);
    m_titleBar->SetBackgroundColour(barBg);

    wxStaticText *title = new wxStaticText(m_titleBar, wxID_ANY, GetTitle());
    title->SetForegroundColour(barFg);
    wxFont tf = GetFont();
    tf.SetWeight(wxFONTWEIGHT_BOLD);
    title->SetFont(tf);

    // Big enough to hit with a finger: at least ~2 text lines square
    int btn = GetCharHeight() * 2;
    wxButton *close = new wxButton(m_titleBar, wxID_ANY, wxS("X"),
                                   wxDefaultPosition, wxSize(btn, btn),
                                   wxBU_EXACTFIT | wxBORDER_NONE);
    close->SetFont(tf);
    close->SetToolTip(_("Close"));
    close->Bind(wxEVT_BUTTON, &PreferencesDialog::OnCloseButton, this);

    wxBoxSizer *bar = new wxBoxSizer(wxHORIZONTAL);
    bar->Add(title, 1, wxALIGN_CENTER_VERTICAL | wxLEFT, pad * 2);
    bar->Add(close, 0, wxALIGN_CENTER_VERTICAL | wxALL, pad);
    m_titleBar->SetSizer(bar);

    // Dragging works from the bar and from the title text
    wxWindow *handles[2] = { m_titleBar, title };
    for (wxWindow *w : handles) {
        w->Bind(wxEVT_LEFT_DOWN, &PreferencesDialog::OnTitleLeftDown, this);
        w->Bind(wxEVT_LEFT_UP, &PreferencesDialog::OnTitleLeftUp, this);
        w->Bind(wxEVT_MOTION, &PreferencesDialog::OnTitleMotion, this);
        w->Bind(wxEVT_MOUSE_CAPTURE_LOST, &PreferencesDialog::OnTitleCaptureLost, this);
    }

    // Put the bar above the generated content
    SetSizer(nullptr, false);   // detach without deleting the generated sizer
    wxBoxSizer *top = new wxBoxSizer(wxVERTICAL);
    top->Add(m_titleBar, 0, wxEXPAND);
    top->Add(content, 1, wxEXPAND);
    SetSizer(top);
}

void PreferencesDialog::OnCloseButton( wxCommandEvent& )
{
    CloseDialog();
}

void PreferencesDialog::OnTitleLeftDown( wxMouseEvent& event )
{
    wxWindow *w = static_cast<wxWindow*>(event.GetEventObject());
    wxPoint screen = w->ClientToScreen(event.GetPosition());
    m_dragOffset = screen - GetPosition();
    m_dragging = true;
    if (!w->HasCapture())
        w->CaptureMouse();
}

void PreferencesDialog::OnTitleMotion( wxMouseEvent& event )
{
    if (!m_dragging || !event.LeftIsDown())
        return;
    wxWindow *w = static_cast<wxWindow*>(event.GetEventObject());
    wxPoint pos = w->ClientToScreen(event.GetPosition()) - m_dragOffset;

    // keep the title bar reachable: never past the screen edges
    wxSize ds = wxGetDisplaySize(), sz = GetSize();
    int barh = m_titleBar ? m_titleBar->GetSize().y : 40;
    pos.x = wxMax(-sz.x + barh * 2, wxMin(pos.x, ds.x - barh * 2));
    pos.y = wxMax(0, wxMin(pos.y, ds.y - barh));
    Move(pos);
}

void PreferencesDialog::OnTitleLeftUp( wxMouseEvent& event )
{
    m_dragging = false;
    wxWindow *w = static_cast<wxWindow*>(event.GetEventObject());
    if (w->HasCapture())
        w->ReleaseMouse();
}

void PreferencesDialog::OnTitleCaptureLost( wxMouseCaptureLostEvent& )
{
    m_dragging = false;
}
#endif // APR_CUSTOM_TITLEBAR

// The generated layout is sized for a desktop screen. Re-fit it with the
// current font, then make sure it is never larger than the display
// (phones / tablets, small laptop screens, rotated displays).
void PreferencesDialog::FitToScreen()
{
    SetMaxSize(wxDefaultSize);
    SetMinSize(wxDefaultSize);
    if (GetSizer()) {
        Layout();
        Fit();
    }

    wxSize ds = wxGetDisplaySize();
    wxSize sz = GetSize();
    int maxw = ds.x * 95 / 100, maxh = ds.y * 90 / 100;
    if (sz.x > maxw || sz.y > maxh) {
        sz.x = wxMin(sz.x, maxw);
        sz.y = wxMin(sz.y, maxh);
        SetSize(sz);
        Layout();
    }
#ifdef __OCPN__ANDROID__
    Move(wxMax(0, (ds.x - sz.x) / 2), wxMax(0, (ds.y - sz.y) / 2));
#else
    Centre(wxBOTH);
#endif
}

bool PreferencesDialog::Show( bool show )
{
    if(show)
        LoadPreferences();
    return PreferencesDialogBase::Show(show);
}

// wxQt (Android) does not route ShowModal() through Show(), so load here too
int PreferencesDialog::ShowModal()
{
    LoadPreferences();
    return PreferencesDialogBase::ShowModal();
}

void PreferencesDialog::LoadPreferences()
{
    {
        // load preferences
        autopilot_route_pi::preferences &p = m_pi.prefs;

        // Mode
        for(unsigned int i=0; i<m_cbMode->GetPageCount(); i++)
            if(m_cbMode->GetPageText(i) == p.mode) {
                m_cbMode->SetSelection(i);
                break;
            }

        m_sXTEP->SetValue(p.xte_multiplier*100);
        m_cbRoutePositionBearingMode->SetSelection(p.route_position_bearing_mode);
        m_sRoutePositionBearingDistance->SetValue(p.route_position_bearing_distance);
        m_sRoutePositionBearingTime->SetValue(p.route_position_bearing_time);
        m_sRoutePositionBearingMaxAngle->SetValue(p.route_position_bearing_max_angle);
        // Active Route Window
        wxCheckListBox *cbActiveRouteItems[2] = {m_cbActiveRouteItems0, m_cbActiveRouteItems1};
        for(unsigned int ind = 0; ind < 2; ind++)
            for(unsigned int i=0; i<cbActiveRouteItems[ind]->GetCount(); i++)
                if(p.active_route_labels[ind].find(cbActiveRouteItems[ind]->GetString(i))
                   != p.active_route_labels[ind].end())
                    cbActiveRouteItems[ind]->Check
                        (i, p.active_route_labels[ind][cbActiveRouteItems[ind]->GetString(i)]);

        // Waypoint Arrival
        m_cbConfirmBearingChange->SetValue(p.confirm_bearing_change);
        m_cbInterceptRoute->SetValue(p.intercept_route);
        m_cComputation->SetSelection(p.computation == autopilot_route_pi::preferences::MERCATOR);

        // Boundary
        m_tBoundary->SetValue(p.boundary_guid);
        m_sBoundaryWidth->SetValue(p.boundary_width);

        // NMEA output
        long l;
        m_cRate->SetSelection(0);
        for(unsigned int i=0; i<m_cRate->GetCount(); i++)
            if(m_cRate->GetString(i).ToLong(&l) && l == p.rate) {
                m_cRate->SetSelection(i);
                break;
            }

        m_cbMagnetic->SetValue(p.magnetic);
        for(unsigned int i=0; i<m_cbNMEASentences->GetCount(); i++)
            if(p.nmea_sentences.find(m_cbNMEASentences->GetString(i)) != p.nmea_sentences.end())
                m_cbNMEASentences->Check(i, p.nmea_sentences[m_cbNMEASentences->GetString(i)]);
    }
    FitToScreen();
}


void PreferencesDialog::OnMode( wxChoicebookEvent& event )
{
}

void PreferencesDialog::OnInformation( wxCommandEvent& event )
{
    wxLaunchDefaultBrowser("https://github.com/seandepagnier/autopilot_route_pi");
}

void PreferencesDialog::OnCancel( wxCommandEvent& event )
{
    CloseDialog();
}

void PreferencesDialog::OnOk( wxCommandEvent& event )
{
    autopilot_route_pi::preferences &p = m_pi.prefs;

    // Mode
    p.mode = m_cbMode->GetPageText(m_cbMode->GetSelection());
    p.xte_multiplier = m_sXTEP->GetValue() / 100.0;
    p.route_position_bearing_mode = (autopilot_route_pi::preferences::RoutePositionBearingMode)
        m_cbRoutePositionBearingMode->GetSelection();
    p.route_position_bearing_distance = m_sRoutePositionBearingDistance->GetValue();
    p.route_position_bearing_time = m_sRoutePositionBearingTime->GetValue();
    p.route_position_bearing_max_angle = m_sRoutePositionBearingMaxAngle->GetValue();
    
    // Active Route Window
    wxCheckListBox *cbActiveRouteItems[2] = {m_cbActiveRouteItems0, m_cbActiveRouteItems1};
    for(unsigned int ind = 0; ind < 2; ind++)
        for(unsigned int i=0; i<cbActiveRouteItems[ind]->GetCount(); i++)
            p.active_route_labels[ind][cbActiveRouteItems[ind]->GetString(i)]
                = cbActiveRouteItems[ind]->IsChecked(i);

    // Waypoint Arrival
    p.confirm_bearing_change = m_cbConfirmBearingChange->GetValue();
    p.intercept_route = m_cbInterceptRoute->GetValue();
    p.computation = (autopilot_route_pi::preferences::ComputationType)m_cComputation->GetSelection();

    // Boundary
    p.boundary_guid = m_tBoundary->GetValue();
    p.boundary_width = m_sBoundaryWidth->GetValue();

    // NMEA output
    long l;
    if(m_cRate->GetStringSelection().ToLong(&l))
        p.rate = l;
    p.magnetic = m_cbMagnetic->GetValue();
    for(unsigned int i=0; i<m_cbNMEASentences->GetCount(); i++)
        p.nmea_sentences[m_cbNMEASentences->GetString(i)] = m_cbNMEASentences->IsChecked(i);

    if(IsModal())
        EndModal(wxID_OK);
    else {
        m_pi.ShowConsoleCanvas(); // update fields
        Hide();
    }
}
