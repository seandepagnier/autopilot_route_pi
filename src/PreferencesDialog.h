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

#include "autopilot_route_pi.h"
#include "AutopilotRouteUI.h"

// Android (wxQt) top-level windows have no native frame: no title bar to drag
// and no close box. Draw our own there. Define APR_CUSTOM_TITLEBAR on other
// platforms only to test it.
#if defined(__OCPN__ANDROID__) && !defined(APR_CUSTOM_TITLEBAR)
#define APR_CUSTOM_TITLEBAR
#endif

class PreferencesDialog : public PreferencesDialogBase
{
public:
    PreferencesDialog(wxWindow *parent, autopilot_route_pi &pi );

    bool Show( bool show = true );
    int ShowModal();
private:
    void OnMode( wxChoicebookEvent& event );
    void OnInformation( wxCommandEvent& event );
    void OnCancel( wxCommandEvent& event );
    void OnOk( wxCommandEvent& event );

    void FitToScreen();
    void LoadPreferences();
    void CloseDialog();

#ifdef APR_CUSTOM_TITLEBAR
    void AddTitleBar();
    void OnTitleLeftDown( wxMouseEvent& event );
    void OnTitleLeftUp( wxMouseEvent& event );
    void OnTitleMotion( wxMouseEvent& event );
    void OnTitleCaptureLost( wxMouseCaptureLostEvent& event );
    void OnCloseButton( wxCommandEvent& event );

    wxPanel *m_titleBar = nullptr;
    wxPoint m_dragOffset;   // pointer position relative to the dialog origin
    bool m_dragging = false;
#endif

    autopilot_route_pi &m_pi;
};
