/***************************************************************************
 *   Copyright (c) 2024 FreeCAD contributors                              *
 *                                                                         *
 *   This file is part of the FreeCAD CAx development system.              *
 *                                                                         *
 *   This library is free software; you can redistribute it and/or         *
 *   modify it under the terms of the GNU Library General Public           *
 *   License as published by the Free Software Foundation; either          *
 *   version 2.1 of the License, or (at your option) any later version.   *
 *                                                                         *
 *   This library is distributed in the hope that it will be useful,      *
 *   but WITHOUT ANY WARRANTY; without even the implied warranty of        *
 *   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the         *
 *   GNU Library General Public License for more details.                  *
 *                                                                         *
 *   You should have received a copy of the GNU Library General Public     *
 *   License along with this library; see the file COPYING.LIB. If not,   *
 *   write to the Free Software Foundation, Inc., 51 Franklin Street,      *
 *   Fifth Floor, Boston, MA  02110-1301 USA                               *
 *                                                                         *
 ***************************************************************************/

#pragma once

#include <QActionGroup>
#include <QPushButton>
#include <FCGlobal.h>
#include <Base/Parameter.h>

namespace Gui
{

/**
 * Navigation indicator widget for the status bar.
 * Shows the active navigation style and allows switching between styles
 * via a popup menu. Also provides orbit style and display settings.
 */
class GuiExport NavigationIndicator: public QPushButton, public ParameterGrp::ObserverType
{
    Q_OBJECT

public:
    explicit NavigationIndicator(QWidget* parent = nullptr);
    ~NavigationIndicator() override;

    void OnChange(Base::Subject<const char*>& rCaller, const char* sReason) override;

protected:
    void changeEvent(QEvent* event) override;

private Q_SLOTS:
    void onStyleTriggered(QAction* action);
    void onOrbitTriggered(QAction* action);
    void onCompactToggled(bool checked);
    void onTooltipToggled(bool checked);
    void onOrbitMenuAboutToShow();

private:
    void buildMenu();
    void retranslateUi();
    void syncStyle();
    void updateIcons();
    QString iconSuffix() const;

    ParameterGrp::handle m_pView;
    ParameterGrp::handle m_pTux;
    ParameterGrp::handle m_pMWin;

    QMenu* m_menu {nullptr};
    QMenu* m_menuSettings {nullptr};
    QMenu* m_menuOrbit {nullptr};
    QActionGroup* m_gStyle {nullptr};
    QActionGroup* m_gOrbit {nullptr};
    QAction* m_aCompact {nullptr};
    QAction* m_aTooltip {nullptr};
    QAction* m_aTurntable {nullptr};
    QAction* m_aTrackball {nullptr};
    QAction* m_aFreeTurntable {nullptr};
    QAction* m_aTrackballClassic {nullptr};
    QAction* m_aRoundedArcball {nullptr};
    QAction* m_aUndefined {nullptr};
};

}  // namespace Gui
