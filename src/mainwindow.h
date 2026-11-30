// Hauptfenster: vier Tabs, Menues, Light/Darkmode, Sprachumschaltung, Login.
// Qt-Standardmuster: setupUi() baut einmalig auf, retranslateUi() setzt alle
// Texte neu (statt das UI bei jedem Sprach-/Login-Wechsel neu aufzubauen).
#pragma once

#include "datastore.h"
#include "protocol.h"
#include <QMainWindow>
#include <QTranslator>

class PrinterWidget;
class PartsWidget;
class MaterialWidget;
class ErrorLogWidget;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
    bool loadDataFolder(const QString &folder);
    DataStore *store() const { return m_store; }
    ProtocolLoader *loader() const { return m_loader; }
    static void applyQtTranslation(bool german);   // Qt-eigene Texte (OK/Abbrechen/Dateidialoge)
protected:
    void keyPressEvent(class QKeyEvent *e) override;
private:
    void setupUi();          // einmalig: Widgets, Tabs, Menues, Verbindungen
    void buildMenus();       // Menues/Actions einmalig anlegen (Texte via retranslateUi)
    void retranslateUi();    // alle Texte neu setzen (Sprache/Login)
    void applyTheme();
    void toggleTheme();
    void switchLanguage();
    void login();
    void chooseDataFolder();
    void runCsvExport();
    void runSqliteExport();
    void runSqliteImport();
    void runReportExport();
    void toggleFullscreen();

    DataStore *m_store;
    ProtocolLoader *m_loader;
    class QTabWidget *m_tabs = nullptr;
    PrinterWidget *m_printerTab = nullptr;
    PartsWidget *m_partsTab = nullptr;
    MaterialWidget *m_materialTab = nullptr;
    ErrorLogWidget *m_errorTab = nullptr;
    class QLabel *m_status;
    class QMenu *m_menuFile = nullptr;
    class QMenu *m_menuView = nullptr;
    class QMenu *m_menuLogin = nullptr;
    class QAction *m_themeAction;
    class QAction *m_fsAction;
    class QAction *m_langAction;
    class QAction *m_loginAction;
    class QAction *m_createAccountAction = nullptr;
    class QAction *m_actFolder = nullptr;
    class QAction *m_actCsv = nullptr;
    class QAction *m_actSqlExport = nullptr;
    class QAction *m_actSqlImport = nullptr;
    class QAction *m_actReport = nullptr;
    class QAction *m_actQuit = nullptr;
    QTranslator *m_translator = nullptr;
    bool m_dark = false;
    bool m_english = false;
};
