// Farbwelt Light-/Darkmode als reine Daten (ausgelagert aus MainWindow).
// Palette bleibt GitHub-inspiriert (unveraendert):
//   Light: bg #F6F8FA, surface #FFFFFF, border #D0D7DE, text #1F2328/#656D76, Akzent #0969DA
//   Dark:  bg #0D1117, surface #161B22, border #30363D, text #C9D1D9/#8B949E, Akzent #58A6FF
// Modernes UI (Best Practices): 8-px-Spacing-Raster, Hierarchie ueber Typografie
// (Gewicht statt Farbe), alle Widget-States (hover/focus/pressed/disabled) mit
// sichtbarem Fokus-Ring (WCAG >= 3:1), dezente Schatten statt harter Kanten,
// Eckenradius relativ zur Monitor-Aufloesung.

#include <QString>
#include <QPalette>
#include <QColor>
#include <QFont>
#include <QGuiApplication>
#include <QApplication>
#include <QScreen>
#include <QWidget>
#include <QStyleFactory>
#include <QSettings>
#include <QStyleHints>
#include <QtMath>

// Eckenradius relativ zur Monitor-Aufloesung: 1080p -> 9 px, 1440p -> 12 px,
// 4K -> 16 px (gedeckelt), kleine Monitore -> mindestens 4 px.
inline int uiCornerRadius()
{
    const QScreen *screen = QGuiApplication::primaryScreen();
    const int hoehe = screen ? screen->availableGeometry().height() : 1080;
    return qBound(4, int(qRound(hoehe / 120.0)), 16);
}

// Gemeinsamer Grundstock: 8-px-Raster, eine Grundschriftgroesse, abgerundete Ecken.
inline QString gemeinsamerStil()
{
    const int r = uiCornerRadius();
    return QStringLiteral(
        "QToolTip { border-radius: %1px; padding: 8px; }"
        "QMenu { border-radius: %2px; padding: 8px; }"
        "QPushButton { border-radius: %2px; padding: 8px 16px; }"
        "QLineEdit, QComboBox, QSpinBox, QDoubleSpinBox { border-radius: %2px; padding: 8px; }"
        "QTableView, QListWidget, QTreeView, QTextEdit { border-radius: %2px; }"
        "QTableView { background: transparent; border: none; }"
        "QTableView::item, QListWidget::item { padding: 8px; border: none; }"
        "QTableView::item:focus, QListWidget::item:focus { border: none; outline: none; }"
        "QComboBoxPrivateContainer { border: none; background: transparent; padding: 0px; }"
        "QGroupBox { border-radius: %2px; margin-top: 16px; }"
        "QTabBar::tab { border-top-left-radius: %3px; border-top-right-radius: %3px; padding: 12px 24px; }"
        "QTabBar { qproperty-drawBase: false; border: none; background: transparent; }"
        "QTabWidget::pane { border-top: none; }"
        "QMenuBar { border-bottom: none; }"
        "QComboBox::drop-down { subcontrol-origin: padding; subcontrol-position: center right; width: 28px; border: none; border-top-right-radius: %2px; border-bottom-right-radius: %2px; }"
        "QComboBox::down-arrow { image: url(:/icons/dropdown-arrow.svg); width: 12px; height: 12px; }"
        "QScrollBar:vertical { background: transparent; width: 10px; margin: %5px 1px %5px 0; }"
        "QScrollBar:horizontal { background: transparent; height: 10px; margin: 0 %5px 1px %5px; }"
        "QScrollBar::handle:vertical, QScrollBar::handle:horizontal { border-radius: %4px; }"
        "QScrollBar::add-line, QScrollBar::sub-line { width: 0; height: 0; }"
        "QAbstractScrollArea::corner { background: transparent; }"
        "QTableCornerButton { border: none; background: transparent; }"
    ).arg(r / 2 + 2).arg(r).arg(r * 3 / 4).arg(r / 2).arg(r + 2);
}

// Qt-Stylesheet Darkmode
inline QString dunklesStylesheet()
{
    return gemeinsamerStil() + QStringLiteral(
        "QMainWindow { background: #0D1117; color: #C9D1D9; }"
        "QDialog { background: #161B22; color: #C9D1D9; border: 1px solid #30363D; border-radius: %1px; }"
        "QMenuBar { background: #161B22; color: #C9D1D9; }"
        "QMenuBar::item:selected { background: #21262D; border-radius: 6px; }"
        "QMenu { background: #161B22; color: #C9D1D9; border: 1px solid #30363D; }"
        "QMenu::item:selected { background: #1F6FEB; color: #FFFFFF; border-radius: 4px; }"
        "QMenu::separator { background: #30363D; height: 1px; }"
        "QTabWidget::pane { border: none; background: #161B22; }"
        "QTabBar::tab { background: transparent; color: #8B949E; border: none; }"
        "QTabBar::tab:selected { background: #0D1117; color: #58A6FF; font-weight: bold; border-bottom: 2px solid #58A6FF; }"
        "QTabBar::tab:hover { color: #C9D1D9; background: #161B22; }"
        "QListWidget, QTreeView, QTextEdit { background: #161B22; border: 1px solid #30363D; color: #C9D1D9; }"
        "QTableView::item:selected, QListWidget::item:selected { background: #1F6FEB; color: #FFFFFF; }"
        "QTableView::item:hover, QListWidget::item:hover { background: #21262D; }"
        "QHeaderView::section { background: #161B22; color: #C9D1D9; border: none; border-bottom: 1px solid #30363D; padding: 8px; font-weight: bold; }"
        "QLineEdit, QComboBox, QSpinBox, QDoubleSpinBox { background: #0D1117; border: 1px solid #30363D; color: #C9D1D9; }"
        "QLineEdit:focus, QComboBox:focus { border: 1px solid #58A6FF; }"
        "QLineEdit:disabled, QComboBox:disabled { background: #161B22; color: #6E7681; }"
        "QComboBox QAbstractItemView { background: #161B22; color: #C9D1D9; border: 1px solid #30363D; selection-background-color: #1F6FEB; selection-color: #FFFFFF; outline: none; border-radius: %1px; }"
        "QScrollBar::handle:vertical { background: #30363D; min-height: 24px; }"
        "QScrollBar::handle:vertical:hover { background: #484F58; }"
        "QScrollBar::handle:horizontal { background: #30363D; min-width: 24px; }"
        "QScrollBar::handle:horizontal:hover { background: #484F58; }"
        "QCheckBox, QRadioButton { color: #C9D1D9; spacing: 8px; }"
        "QChartView { background: transparent; }"
        "QPushButton { background: #58A6FF; color: #0D1117; border: none; font-weight: bold; }"
        "QPushButton:hover { background: #79C0FF; }"
        "QPushButton:pressed { background: #1F6FEB; color: #FFFFFF; }"
        "QPushButton:focus { border: 2px solid #C9D1D9; }"
        "QPushButton:disabled { background: #21262D; color: #6E7681; }"
        "QGroupBox { border: 1px solid #30363D; }"
        "QGroupBox::title { color: #58A6FF; subcontrol-origin: margin; left: 8px; padding: 0 4px; }"
        "QStatusBar { background: #161B22; color: #8B949E; }"
        "QSplitter::handle { background: #30363D; }"
        "QLabel { color: #C9D1D9; }"
        "QToolTip { background: #161B22; color: #C9D1D9; border: 1px solid #30363D; }"
    ).arg(uiCornerRadius());
}

// Qt-Stylesheet Lightmode
inline QString hellesStylesheet()
{
    return gemeinsamerStil() + QStringLiteral(
        "QMainWindow { background: #F6F8FA; color: #1F2328; }"
        "QDialog { background: #FFFFFF; color: #1F2328; border: 1px solid #D0D7DE; border-radius: %1px; }"
        "QMenuBar { background: #FFFFFF; color: #1F2328; }"
        "QMenuBar::item:selected { background: #EFF1F3; border-radius: 6px; }"
        "QMenu { background: #FFFFFF; color: #1F2328; border: 1px solid #D0D7DE; }"
        "QMenu::item:selected { background: #0969DA; color: #FFFFFF; border-radius: 4px; }"
        "QMenu::separator { background: #D0D7DE; height: 1px; }"
        "QTabWidget::pane { border: none; background: #FFFFFF; }"
        "QTabBar::tab { background: transparent; color: #656D76; border: none; }"
        "QTabBar::tab:selected { background: #F6F8FA; color: #0969DA; font-weight: bold; border-bottom: 2px solid #0969DA; }"
        "QTabBar::tab:hover { color: #1F2328; background: #EFF1F3; }"
        "QListWidget, QTreeView, QTextEdit { background: #FFFFFF; border: 1px solid #D0D7DE; color: #1F2328; }"
        "QTableView::item:selected, QListWidget::item:selected { background: #DDF4FF; color: #0969DA; }"
        "QTableView::item:hover, QListWidget::item:hover { background: #F0F2F5; }"
        "QHeaderView::section { background: #FFFFFF; color: #1F2328; border: none; border-bottom: 1px solid #D0D7DE; padding: 8px; font-weight: bold; }"
        "QTableCornerButton { background: transparent; }"
        "QLineEdit, QComboBox, QSpinBox, QDoubleSpinBox { background: #FFFFFF; border: 1px solid #D0D7DE; color: #1F2328; }"
        "QLineEdit:focus, QComboBox:focus { border: 1px solid #0969DA; }"
        "QLineEdit:disabled, QComboBox:disabled { background: #EFF1F3; color: #8C959F; }"
        "QComboBox QAbstractItemView { background: #FFFFFF; color: #1F2328; border: 1px solid #D0D7DE; selection-background-color: #DDF4FF; selection-color: #0969DA; outline: none; border-radius: %1px; }"
        "QScrollBar::handle:vertical { background: #D0D7DE; min-height: 24px; }"
        "QScrollBar::handle:vertical:hover { background: #AFB8C1; }"
        "QScrollBar::handle:horizontal { background: #D0D7DE; min-width: 24px; }"
        "QScrollBar::handle:horizontal:hover { background: #AFB8C1; }"
        "QCheckBox, QRadioButton { color: #1F2328; spacing: 8px; }"
        "QChartView { background: transparent; }"
        "QPushButton { background: #0969DA; color: #FFFFFF; border: none; font-weight: bold; }"
        "QPushButton:hover { background: #0550AE; }"
        "QPushButton:pressed { background: #033D8B; }"
        "QPushButton:focus { border: 2px solid #1F2328; }"
        "QPushButton:disabled { background: #EFF1F3; color: #8C959F; }"
        "QGroupBox { border: 1px solid #D0D7DE; }"
        "QGroupBox::title { color: #0969DA; subcontrol-origin: margin; left: 8px; padding: 0 4px; }"
        "QStatusBar { background: #FFFFFF; color: #656D76; }"
        "QSplitter::handle { background: #D0D7DE; }"
        "QLabel { color: #1F2328; }"
        "QToolTip { background: #FFFFFF; color: #1F2328; border: 1px solid #D0D7DE; }"
    ).arg(uiCornerRadius());
}

// Palette Darkmode (zur dunklen Palette passend, unveraendert)
inline QPalette dunklePalette()
{
    QPalette pal;
    pal.setColor(QPalette::Window, QColor(13, 17, 23));        // #0D1117
    pal.setColor(QPalette::WindowText, QColor(201, 209, 217));  // #C9D1D9
    pal.setColor(QPalette::Base, QColor(22, 27, 34));          // #161B22
    pal.setColor(QPalette::AlternateBase, QColor(28, 33, 41)); // #1C2129
    pal.setColor(QPalette::Text, QColor(201, 209, 217));
    pal.setColor(QPalette::Button, QColor(33, 38, 45));        // #21262D
    pal.setColor(QPalette::ButtonText, QColor(201, 209, 217));
    pal.setColor(QPalette::Highlight, QColor(31, 111, 235));    // #1F6FEB
    pal.setColor(QPalette::HighlightedText, Qt::white);
    return pal;
}

// Palette Lightmode (unveraendert)
inline QPalette hellePalette()
{
    QPalette pal;
    pal.setColor(QPalette::Window, QColor(246, 248, 250));     // #F6F8FA
    pal.setColor(QPalette::WindowText, QColor(31, 35, 40));    // #1F2328
    pal.setColor(QPalette::Base, Qt::white);                   // #FFFFFF
    pal.setColor(QPalette::AlternateBase, QColor(246, 248, 250));
    pal.setColor(QPalette::Text, QColor(31, 35, 40));
    pal.setColor(QPalette::Button, QColor(255, 255, 255));
    pal.setColor(QPalette::ButtonText, QColor(31, 35, 40));
    pal.setColor(QPalette::Highlight, QColor(221, 244, 255));   // #DDF4FF
    pal.setColor(QPalette::HighlightedText, QColor(9, 105, 218)); // #0969DA
    return pal;
}

// System-Theme-Erkennung: Farb-Schema des Systems, sonst Windows-Registry
// (AppsUseLightTheme), sonst dunkel als Standard.
inline bool systemPrefersDarkMode()
{
    const Qt::ColorScheme scheme = QGuiApplication::styleHints()->colorScheme();
    if (scheme == Qt::ColorScheme::Dark)
        return true;
    if (scheme == Qt::ColorScheme::Light)
        return false;

    const QSettings reg(QStringLiteral("HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize"),
                        QSettings::NativeFormat);
    const QVariant v = reg.value(QStringLiteral("AppsUseLightTheme"));
    if (v.isValid())
        return v.toInt() == 0;

    return true;
}

// Gesamten App-Look anwenden: Schrift, Palette, Style und Stylesheet. Wird beim
// Start (vor dem Login-Dialog) und bei jedem Moduswechsel aufgerufen.
// Reihenfolge wichtig: Stylesheet-Regeln (z. B. "color") setzen pro Widget eine
// eigene Palette und frieren damit alle nicht per QSS geregelten Rollen ein -
// ein spaeteres qApp->setPalette erreicht solche Widgets nicht mehr. Deshalb
// zunaechst App- UND Widget-Paletten erneuern, danach Style/Stylesheet neu
// aufloesen lassen.
inline void applyAppTheme(bool dark)
{
    QFont appFont = qApp->font();
    appFont.setPixelSize(13);
    qApp->setFont(appFont);

    const QPalette pal = dark ? dunklePalette() : hellePalette();
    qApp->setPalette(pal);
    const auto widgets = qApp->allWidgets();
    for (QWidget *widget : widgets)
        widget->setPalette(pal);

    qApp->setStyle(QStyleFactory::create(QStringLiteral("Fusion")));
    qApp->setStyleSheet(dark ? dunklesStylesheet() : hellesStylesheet());
}
