/***************************************************************************
 * Project:  OpenCPN autopilot_route_pi
 * Purpose:  Minimal wxChoicebook replacement for Android
 *
 * OpenCPN on Android links wxWidgets statically and only exports the
 * classes it uses itself; wxChoicebook is not one of them, so a plugin
 * that uses it fails dlopen ("cannot locate symbol _ZTV12wxChoicebook").
 * wxNotebook loads, but its tabs do not fit a phone-sized dialog.
 *
 * APChoicebook is a wxPanel with a wxChoice on top and one page shown
 * below it, with the subset of the wxBookCtrlBase API that the generated
 * PreferencesDialogBase uses. It sends wxEVT_NOTEBOOK_PAGE_CHANGED
 * (a wxBookCtrlEvent, like wxChoicebook's own event) when the page changes.
 *
 *   This program is free software; you can redistribute it and/or modify
 *   it under the terms of the GNU General Public License as published by
 *   the Free Software Foundation; either version 3 of the License, or
 *   (at your option) any later version.
 ***************************************************************************/

#ifndef APCHOICEBOOK_H
#define APCHOICEBOOK_H

#include <vector>

#include <wx/panel.h>
#include <wx/choice.h>
#include <wx/sizer.h>
#include <wx/bookctrl.h>
#include <wx/notebook.h>   // wxEVT_NOTEBOOK_PAGE_CHANGED

class APChoicebook : public wxPanel
{
public:
    APChoicebook(wxWindow *parent, wxWindowID id,
                 const wxPoint &pos = wxDefaultPosition,
                 const wxSize &size = wxDefaultSize, long WXUNUSED(style) = 0)
        : wxPanel(parent, id, pos, size, wxTAB_TRAVERSAL), m_sel(wxNOT_FOUND)
    {
        m_choice = new wxChoice(this, wxID_ANY);
        m_sizer = new wxBoxSizer(wxVERTICAL);
        m_sizer->Add(m_choice, 0, wxEXPAND | wxBOTTOM, 4);
        SetSizer(m_sizer);
        m_choice->Bind(wxEVT_CHOICE, &APChoicebook::OnChoice, this);
    }

    bool AddPage(wxWindow *page, const wxString &text, bool select = false,
                 int WXUNUSED(imageId) = -1)
    {
        if (!page)
            return false;
        m_pages.push_back(page);
        m_choice->Append(text);
        m_sizer->Add(page, 1, wxEXPAND);
        page->Hide();
        if (select || m_sel == wxNOT_FOUND)
            ChangeTo(m_pages.size() - 1, false);
        InvalidateBestSize();
        return true;
    }

    size_t GetPageCount() const { return m_pages.size(); }
    wxWindow *GetPage(size_t n) const { return n < m_pages.size() ? m_pages[n] : NULL; }
    wxString GetPageText(size_t n) const
    {
        return n < m_pages.size() ? m_choice->GetString(n) : wxString();
    }
    int GetSelection() const { return m_sel; }
    int SetSelection(size_t n) { return ChangeTo(n, true); }
    int ChangeSelection(size_t n) { return ChangeTo(n, false); }

protected:
    // Room for the choice plus the largest page, so the dialog does not
    // need to resize when the selection changes.
    wxSize DoGetBestSize() const override
    {
        wxSize choice = m_choice->GetBestSize(), page(0, 0);
        for (wxWindow *p : m_pages)
            page.IncTo(p->GetBestSize());
        return wxSize(wxMax(choice.x, page.x), choice.y + 4 + page.y);
    }

private:
    int ChangeTo(size_t n, bool sendEvent)
    {
        if (n >= m_pages.size())
            return wxNOT_FOUND;
        int old = m_sel;
        if (old == (int)n)
            return old;
        if (old != wxNOT_FOUND)
            m_pages[old]->Hide();
        m_sel = (int)n;
        m_pages[n]->Show();
        m_choice->SetSelection((int)n);
        Layout();
        if (sendEvent) {
            wxBookCtrlEvent ev(wxEVT_NOTEBOOK_PAGE_CHANGED, GetId(), m_sel, old);
            ev.SetEventObject(this);
            GetEventHandler()->ProcessEvent(ev);
        }
        return old;
    }

    void OnChoice(wxCommandEvent &event) { ChangeTo(event.GetSelection(), true); }

    wxChoice *m_choice;
    wxBoxSizer *m_sizer;
    std::vector<wxWindow *> m_pages;
    int m_sel;
};

#endif // APCHOICEBOOK_H
