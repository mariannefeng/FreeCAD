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

#include <string>

#include <QAction>
#include <QActionGroup>
#include <QApplication>
#include <QIcon>
#include <QMenu>
#include <QString>

#include <App/Application.h>
#include <Base/Console.h>
#include <Base/Parameter.h>

#include "NavigationIndicator.h"
#include "Navigation/NavigationStyle.h"

using namespace Gui;

// Maps C++ type name (e.g. "Gui::BlenderNavigationStyle") to icon base name
// (e.g. "NavigationBlender"), matching the SVG naming convention.
static const std::map<std::string, QString> s_iconNames = {
    {"Gui::BlenderNavigationStyle", QStringLiteral("NavigationBlender")},
    {"Gui::CADNavigationStyle", QStringLiteral("NavigationCAD")},
    {"Gui::GestureNavigationStyle", QStringLiteral("NavigationGesture")},
    {"Gui::MayaGestureNavigationStyle", QStringLiteral("NavigationMayaGesture")},
    {"Gui::OpenCascadeNavigationStyle", QStringLiteral("NavigationOpenCascade")},
    {"Gui::InventorNavigationStyle", QStringLiteral("NavigationOpenInventor")},
    {"Gui::OpenSCADNavigationStyle", QStringLiteral("NavigationOpenSCAD")},
    {"Gui::RevitNavigationStyle", QStringLiteral("NavigationRevit")},
    {"Gui::SiemensNXNavigationStyle", QStringLiteral("NavigationSiemensNX")},
    {"Gui::SolidWorksNavigationStyle", QStringLiteral("NavigationSolidWorks")},
    {"Gui::TinkerCADNavigationStyle", QStringLiteral("NavigationTinkerCAD")},
    {"Gui::TouchpadNavigationStyle", QStringLiteral("NavigationTouchpad")},
};

NavigationIndicator::NavigationIndicator(QWidget* parent)
    : QPushButton(parent)
{
    m_pView = App::GetApplication().GetParameterGroupByPath("User parameter:BaseApp/Preferences/View");
    m_pTux = App::GetApplication().GetParameterGroupByPath("User parameter:Tux/NavigationIndicator");
    m_pMWin = App::GetApplication().GetParameterGroupByPath(
        "User parameter:BaseApp/Preferences/MainWindow"
    );

    setFlat(true);
    setMinimumWidth(50);
    setObjectName(QStringLiteral("NavigationIndicator"));
    //: A context menu action used to show or hide the Navigation Indicator in the status bar
    setWindowTitle(tr("Navigation Indicator"));

    buildMenu();
    setMenu(m_menu);

    connect(m_gStyle, &QActionGroup::triggered, this, &NavigationIndicator::onStyleTriggered);
    connect(m_gOrbit, &QActionGroup::triggered, this, &NavigationIndicator::onOrbitTriggered);
    connect(m_aCompact, &QAction::toggled, this, &NavigationIndicator::onCompactToggled);
    connect(m_aTooltip, &QAction::toggled, this, &NavigationIndicator::onTooltipToggled);
    connect(m_menuOrbit, &QMenu::aboutToShow, this, &NavigationIndicator::onOrbitMenuAboutToShow);
    connect(m_menu, &QMenu::aboutToHide, this, &QWidget::clearFocus);

    m_pView->Attach(this);
    m_pMWin->Attach(this);

    if (m_pTux->GetBool("Compact", false)) {
        m_aCompact->setChecked(true);
    }

    retranslateUi();
    syncStyle();
    adjustSize();
}

NavigationIndicator::~NavigationIndicator()
{
    m_pView->Detach(this);
    m_pMWin->Detach(this);
}

void NavigationIndicator::buildMenu()
{
    m_menu = new QMenu(this);
    m_menuSettings = new QMenu(m_menu);
    m_menuOrbit = new QMenu(m_menu);

    m_aCompact = new QAction(m_menuSettings);
    m_aCompact->setCheckable(true);

    m_aTooltip = new QAction(m_menuSettings);
    m_aTooltip->setCheckable(true);

    m_gOrbit = new QActionGroup(m_menuSettings);

    m_aTurntable = new QAction(m_gOrbit);
    m_aTurntable->setCheckable(true);

    m_aFreeTurntable = new QAction(m_gOrbit);
    m_aFreeTurntable->setCheckable(true);

    m_aTrackball = new QAction(m_gOrbit);
    m_aTrackball->setCheckable(true);

    m_aTrackballClassic = new QAction(m_gOrbit);
    m_aTrackballClassic->setCheckable(true);

    m_aRoundedArcball = new QAction(m_gOrbit);
    m_aRoundedArcball->setCheckable(true);

    m_menuOrbit->addAction(m_aRoundedArcball);
    m_menuOrbit->addAction(m_aTrackball);
    m_menuOrbit->addAction(m_aTrackballClassic);
    m_menuOrbit->addAction(m_aTurntable);
    m_menuOrbit->addAction(m_aFreeTurntable);

    m_menuSettings->addMenu(m_menuOrbit);
    m_menuSettings->addSeparator();
    m_menuSettings->addAction(m_aCompact);
    m_menuSettings->addAction(m_aTooltip);

    m_gStyle = new QActionGroup(m_menu);

    m_aUndefined = new QAction(m_gStyle);
    m_aUndefined->setIcon(QIcon(QStringLiteral(":/icons/NavigationUndefined.svg")));
    m_aUndefined->setObjectName(QStringLiteral("Indicator_NavigationUndefined"));

    // Hardcoded style list — these are the fixed set of navigation styles in FreeCAD.
    // Each entry is {type name stored in preferences, display name, icon base name}.
    struct StyleDef
    {
        const char* typeName;
        const char* displayName;
        const char* iconBase;
    };
    static const StyleDef styles[] = {
        {"Gui::BlenderNavigationStyle", "Blender", "NavigationBlender"},
        {"Gui::CADNavigationStyle", "CAD", "NavigationCAD"},
        {"Gui::GestureNavigationStyle", "Gesture", "NavigationGesture"},
        {"Gui::MayaGestureNavigationStyle", "MayaGesture", "NavigationMayaGesture"},
        {"Gui::OpenCascadeNavigationStyle", "OpenCascade", "NavigationOpenCascade"},
        {"Gui::InventorNavigationStyle", "OpenInventor", "NavigationOpenInventor"},
        {"Gui::OpenSCADNavigationStyle", "OpenSCAD", "NavigationOpenSCAD"},
        {"Gui::RevitNavigationStyle", "Revit", "NavigationRevit"},
        {"Gui::SiemensNXNavigationStyle", "Siemens NX", "NavigationSiemensNX"},
        {"Gui::SolidWorksNavigationStyle", "SolidWorks", "NavigationSolidWorks"},
        {"Gui::TinkerCADNavigationStyle", "TinkerCAD", "NavigationTinkerCAD"},
        {"Gui::TouchpadNavigationStyle", "Touchpad", "NavigationTouchpad"},
    };

    for (const auto& s : styles) {
        auto* action = new QAction(m_gStyle);
        action->setText(QString::fromLatin1(s.displayName) + QStringLiteral("  "));
        action->setData(QByteArray(s.typeName));
        action->setObjectName(
            QStringLiteral("Indicator_Navigation")
            + QString::fromLatin1(s.displayName).remove(QLatin1Char(' '))
        );
        m_menu->addAction(action);
    }

    m_menu->addMenu(m_menuSettings);
    m_menu->addSeparator();
    m_menu->addAction(m_aUndefined);

    updateIcons();
}

QString NavigationIndicator::iconSuffix() const
{
    QString stylesheet = QString::fromStdString(m_pMWin->GetASCII("StyleSheet"));
    return stylesheet.toLower().contains(QLatin1String("dark")) ? QStringLiteral("light")
                                                                : QStringLiteral("dark");
}

void NavigationIndicator::updateIcons()
{
    QString suffix = iconSuffix();
    for (auto* action : m_gStyle->actions()) {
        if (action == m_aUndefined) {
            continue;
        }
        std::string typeName = action->data().toByteArray().toStdString();
        auto it = s_iconNames.find(typeName);
        if (it != s_iconNames.end()) {
            QString path = QStringLiteral(":/icons/") + it->second + QStringLiteral("_") + suffix
                + QStringLiteral(".svg");
            action->setIcon(QIcon(path));
        }
    }
}

void NavigationIndicator::syncStyle()
{
    std::string current = m_pView->GetASCII("NavigationStyle", "");

    m_gStyle->blockSignals(true);

    bool found = false;
    for (auto* action : m_gStyle->actions()) {
        if (action == m_aUndefined) {
            continue;
        }
        if (action->data().toByteArray().toStdString() == current) {
            found = true;
            menu()->setDefaultAction(action);
            setIcon(action->icon());
            // In compact mode show only the icon; fall back to text if icon didn't load.
            if (!m_pTux->GetBool("Compact", false) || icon().isNull()) {
                setText(action->text());
                adjustSize();
            }
            else {
                setText(QString());
                adjustSize();
            }
            break;
        }
    }

    if (!found) {
        if (current.empty()) {
            // No style set yet — default to CAD. The resulting OnChange fires syncStyle()
            // again (inner call) which will display the newly-set style correctly.
            m_gStyle->blockSignals(false);
            m_pView->SetASCII(
                "NavigationStyle",
                std::string(Gui::CADNavigationStyle::getClassTypeId().getName())
            );
            return;
        }
        // Stored style not in our list — show "Undefined" placeholder
        m_aUndefined->setVisible(true);
        menu()->setDefaultAction(m_aUndefined);
        setIcon(m_aUndefined->icon());
        if (!m_pTux->GetBool("Compact", false)) {
            setText(m_aUndefined->text());
            adjustSize();
        }
    }
    else {
        m_aUndefined->setVisible(false);
    }

    m_gStyle->blockSignals(false);
}

void NavigationIndicator::OnChange(Base::Subject<const char*>& /*rCaller*/, const char* sReason)
{
    if (strcmp(sReason, "NavigationStyle") == 0) {
        syncStyle();
    }
    else if (strcmp(sReason, "StyleSheet") == 0) {
        updateIcons();
        syncStyle();
    }
}

void NavigationIndicator::changeEvent(QEvent* event)
{
    if (event->type() == QEvent::LanguageChange) {
        retranslateUi();
        syncStyle();
        adjustSize();
    }
    else {
        QPushButton::changeEvent(event);
    }
}

void NavigationIndicator::retranslateUi()
{
    m_menuSettings->setTitle(tr("Settings"));
    m_menuOrbit->setTitle(tr("Orbit style"));
    m_aCompact->setText(tr("Compact"));
    m_aTooltip->setText(tr("Tooltip"));
    m_aTurntable->setText(tr("Turntable"));
    m_aFreeTurntable->setText(tr("Free Turntable"));
    m_aTrackball->setText(tr("Trackball"));
    m_aTrackballClassic->setText(tr("Trackball Classic"));
    m_aRoundedArcball->setText(tr("Rounded Arcball"));
    m_aUndefined->setText(tr("Undefined"));
}

void NavigationIndicator::onStyleTriggered(QAction* action)
{
    std::string style = action->data().toByteArray().constData();
    Base::Console().message("NavigationIndicator: navigation style set to %s\n", style.c_str());
    // Writing to m_pView fires OnChange -> syncStyle
    m_pView->SetASCII("NavigationStyle", style);
}

void NavigationIndicator::onOrbitTriggered(QAction* action)
{
    int style = 0;
    if (action == m_aTurntable) {
        style = static_cast<int>(NavigationStyle::Turntable);
    }
    else if (action == m_aTrackball) {
        style = static_cast<int>(NavigationStyle::Trackball);
    }
    else if (action == m_aFreeTurntable) {
        style = static_cast<int>(NavigationStyle::FreeTurntable);
    }
    else if (action == m_aTrackballClassic) {
        style = static_cast<int>(NavigationStyle::TrackballClassic);
    }
    else if (action == m_aRoundedArcball) {
        style = static_cast<int>(NavigationStyle::RoundedArcball);
    }
    m_pView->SetInt("OrbitStyle", style);
}

void NavigationIndicator::onCompactToggled(bool checked)
{
    m_pTux->SetBool("Compact", checked);
    if (checked) {
        setText(QString());
    }
    else {
        syncStyle();
    }
    adjustSize();
}

void NavigationIndicator::onTooltipToggled(bool checked)
{
    m_pTux->SetBool("Tooltip", checked);
}

void NavigationIndicator::onOrbitMenuAboutToShow()
{
    int orbitStyle = m_pView->GetInt("OrbitStyle", static_cast<int>(NavigationStyle::RoundedArcball));

    m_gOrbit->blockSignals(true);
    if (orbitStyle == static_cast<int>(NavigationStyle::Turntable)) {
        m_aTurntable->setChecked(true);
    }
    else if (orbitStyle == static_cast<int>(NavigationStyle::Trackball)) {
        m_aTrackball->setChecked(true);
    }
    else if (orbitStyle == static_cast<int>(NavigationStyle::FreeTurntable)) {
        m_aFreeTurntable->setChecked(true);
    }
    else if (orbitStyle == static_cast<int>(NavigationStyle::TrackballClassic)) {
        m_aTrackballClassic->setChecked(true);
    }
    else {
        m_aRoundedArcball->setChecked(true);
    }
    m_gOrbit->blockSignals(false);
}
