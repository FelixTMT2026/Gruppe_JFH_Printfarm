// Implementierung siehe mainwindow.h.

#include "mainwindow.h"
#include "theme.h"
#include "druckerwidget.h"
#include "teilewidget.h"
#include "materialwidget.h"
#include "fehlerlogwidget.h"
#include "dialogs.h"
#include "plotwidget.h"
#include "auth.h"
#include <QTabWidget>
#include <QMenuBar>
#include <QMenu>
#include <QAction>
#include <QStatusBar>
#include <QLabel>
#include <QFileDialog>
#include <QMessageBox>
#include <QApplication>
#include <QGuiApplication>
#include <QKeyEvent>
#include <QLibraryInfo>
#include <QChart>
#include <QChartView>

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent)
{
    setWindowTitle(tr("PrintFarm - Monitoring der 3D-Druckerfarm"));

    const QRect screenGeo = QGuiApplication::primaryScreen()->availableGeometry();
    setMinimumSize(qMax(480, screenGeo.width() / 2),
                   qMax(320, screenGeo.height() / 2));
    resize(qMin(1280, screenGeo.width()),
           qMin(840, screenGeo.height()));

    m_store = new DataStore(this);
    m_loader = new ProtocolLoader(this);

    m_dark = systemPrefersDarkMode();

    m_status = new QLabel(this);
    statusBar()->addPermanentWidget(m_status);
    statusBar()->showMessage(tr("Bereit"));

    applyTheme();
    applyQtTranslation(!m_english);
    setupUi();
}

// Qt-eigene Texte (OK/Abbrechen/Dateidialoge) passend zur App-Sprache laden.
// Deutsch: qtbase_de aus der Qt-Installation; English: Qt-Standardtexte.
void MainWindow::applyQtTranslation(bool german)
{
    static QTranslator *qtTranslator = nullptr;
    if (qtTranslator) {
        qApp->removeTranslator(qtTranslator);
        qtTranslator->deleteLater();
        qtTranslator = nullptr;
    }
    if (!german)
        return;
    qtTranslator = new QTranslator(qApp);
    if (!qtTranslator->load(QStringLiteral("qtbase_de"),
                            QLibraryInfo::path(QLibraryInfo::TranslationsPath))) {
        qtTranslator->deleteLater();   // nicht gefunden: Qt-Standardtexte behalten
        qtTranslator = nullptr;
        return;
    }
    qApp->installTranslator(qtTranslator);
}

void MainWindow::setupUi()
{
    m_tabs = new QTabWidget(this);
    m_tabs->setTabPosition(QTabWidget::North);
    m_tabs->tabBar()->setExpanding(true);
    m_tabs->setDocumentMode(true);
    m_printerTab = new PrinterWidget(m_store, m_loader, this);
    m_partsTab = new PartsWidget(m_store, m_loader, this);
    m_materialTab = new MaterialWidget(m_store, this);
    m_errorTab = new ErrorLogWidget(m_store, this);
    m_tabs->addTab(m_printerTab, QString());
    m_tabs->addTab(m_partsTab, QString());
    m_tabs->addTab(m_materialTab, QString());
    m_tabs->addTab(m_errorTab, QString());

    setCentralWidget(m_tabs);

    connect(m_printerTab, &PrinterWidget::statusMessage, this, [this](const QString &t) {
        m_status->setText(t);
    });
    connect(m_partsTab, &PartsWidget::statusMessage, this, [this](const QString &t) {
        m_status->setText(t);
    });

    buildMenus();
    retranslateUi();
}

void MainWindow::buildMenus()
{
    m_menuFile = menuBar()->addMenu(QString());
    auto *datei = m_menuFile;
    m_actFolder = datei->addAction(QString());
    connect(m_actFolder, &QAction::triggered, this, &MainWindow::chooseDataFolder);
    m_actCsv = datei->addAction(QString());
    connect(m_actCsv, &QAction::triggered, this, &MainWindow::runCsvExport);
    m_actSqlExport = datei->addAction(QString());
    connect(m_actSqlExport, &QAction::triggered, this, &MainWindow::runSqliteExport);
    m_actSqlImport = datei->addAction(QString());
    connect(m_actSqlImport, &QAction::triggered, this, &MainWindow::runSqliteImport);
    m_actReport = datei->addAction(QString());
    connect(m_actReport, &QAction::triggered, this, &MainWindow::runReportExport);
    datei->addSeparator();
    m_actQuit = datei->addAction(QString());
    connect(m_actQuit, &QAction::triggered, qApp, &QApplication::quit);

    m_menuView = menuBar()->addMenu(QString());
    auto *ansicht = m_menuView;
    m_themeAction = ansicht->addAction(tr("Darkmode umschalten"));
    m_themeAction->setCheckable(true);
    m_themeAction->setChecked(m_dark);
    connect(m_themeAction, &QAction::triggered, this, &MainWindow::toggleTheme);
    m_fsAction = ansicht->addAction(tr("Vollbild (F)"));
    m_fsAction->setCheckable(true);
    connect(m_fsAction, &QAction::triggered, this, [this]() { toggleFullscreen(); });
    m_langAction = ansicht->addAction(m_english ? tr("Zu Deutsch wechseln") : tr("Switch to English"));
    connect(m_langAction, &QAction::triggered, this, &MainWindow::switchLanguage);

    m_menuLogin = menuBar()->addMenu(QString());
    auto *loginMenu = m_menuLogin;
    m_loginAction = loginMenu->addAction(
        Auth::role() == Auth::None ? tr("Anmelden...")
        : tr("Abmelden (%1)").arg(Auth::userName()));
    connect(m_loginAction, &QAction::triggered, this, &MainWindow::login);
    m_createAccountAction = loginMenu->addAction(QString());
    {
        auto *aCreate = m_createAccountAction;
        connect(aCreate, &QAction::triggered, this, [this]() {
            CreateAccountDialog dlg(this);
            if (dlg.exec() == QDialog::Accepted && dlg.eingabenGueltig()) {
                QString err;
                if (Auth::createAccount(dlg.userName(), dlg.password(), dlg.role(), &err))
                    m_store->log(LogEntry::System, tr("Neuer Account: %1").arg(dlg.userName()));
                else
                    QMessageBox::warning(this, tr("Account erstellen"), err);
            }
        });
    }
}

// Alle Texte neu setzen (Sprache/Login), ohne das UI neu aufzubauen
void MainWindow::retranslateUi()
{
    setWindowTitle(tr("PrintFarm - Monitoring der 3D-Druckerfarm"));
    m_menuFile->setTitle(tr("&Datei"));
    m_actFolder->setText(tr("Datenordner wählen..."));
    m_actCsv->setText(tr("CSV exportieren (drucker_out/auftraege_out)..."));
    m_actSqlExport->setText(tr("SQLite exportieren..."));
    m_actSqlImport->setText(tr("SQLite importieren..."));
    m_actReport->setText(tr("Bericht exportieren..."));
    m_actQuit->setText(tr("Beenden"));
    m_menuView->setTitle(tr("&Ansicht"));
    m_themeAction->setText(tr("Darkmode umschalten"));
    m_fsAction->setText(tr("Vollbild (F)"));
    m_langAction->setText(m_english ? tr("Zu Deutsch wechseln") : tr("Switch to English"));
    m_menuLogin->setTitle(tr("&Anmeldung"));
    m_loginAction->setText(Auth::role() == Auth::None ? tr("Anmelden...")
                                                      : tr("Abmelden (%1)").arg(Auth::userName()));
    m_createAccountAction->setText(tr("Account erstellen..."));
    m_createAccountAction->setVisible(Auth::role() == Auth::Admin);
    m_tabs->setTabText(0, tr("Druckerliste"));
    m_tabs->setTabText(1, tr("Gedruckte Teile"));
    m_tabs->setTabText(2, tr("Material"));
    m_tabs->setTabText(3, tr("Fehlerlog"));
    m_printerTab->retranslateUi();
    m_partsTab->retranslateUi();
    m_materialTab->retranslateUi();
    m_errorTab->retranslateUi();
}

bool MainWindow::loadDataFolder(const QString &folder)
{
    m_loader->loadIndex(folder);
    if (!m_store->loadFromFolder(folder))
        return false;
    statusBar()->showMessage(tr("Daten geladen aus %1 (%2 Drucker, %3 Aufträge)")
        .arg(folder).arg(m_store->printer().size()).arg(m_store->auftraege().size()));
    return true;
}

void MainWindow::chooseDataFolder()
{
    const QString dir = QFileDialog::getExistingDirectory(this, tr("Datenordner wählen"),
                                                          m_store->dataFolder());
    if (dir.isEmpty()) return;
    loadDataFolder(dir);
}

void MainWindow::runCsvExport()
{
    if (!Auth::mayExport()) {
        m_store->log(LogEntry::System, tr("Export verweigert (nicht angemeldet): CSV-Export"));
        QMessageBox::information(this, tr("Rechte"), tr("Bitte zuerst anmelden."));
        return;
    }
    const QString dir = QFileDialog::getExistingDirectory(this, tr("Zielordner für CSV-Export"));
    if (dir.isEmpty()) return;
    QString err;
    if (m_store->exportCsv(dir, &err))
        statusBar()->showMessage(tr("CSV-Export erfolgreich nach %1").arg(dir));
    else
        QMessageBox::warning(this, tr("Export"), err);
}

void MainWindow::runSqliteExport()
{

    if (!Auth::mayExport()) {
        m_store->log(LogEntry::System, tr("Export verweigert (nicht angemeldet): SQLite-Export"));
        QMessageBox::information(this, tr("Rechte"), tr("Bitte zuerst anmelden."));
        return;
    }
    const QString path = QFileDialog::getSaveFileName(this, tr("SQLite-Datei speichern"),
                                                      QStringLiteral("PrintFarm_daten_out.sqlite"),
                                                      tr("SQLite (*.sqlite)"));
    if (path.isEmpty()) return;
    QString err;
    if (m_store->exportSqlite(path, &err))
        statusBar()->showMessage(tr("SQLite-Export erfolgreich: %1").arg(path));
    else
        QMessageBox::warning(this, tr("Export"), err);
}

void MainWindow::runSqliteImport()
{

    if (!Auth::mayExport()) {
        QMessageBox::information(this, tr("Rechte"), tr("Bitte zuerst anmelden."));
        return;
    }
    const QString path = QFileDialog::getOpenFileName(this, tr("SQLite-Datei importieren"),
                                                      m_store->dataFolder(),
                                                      tr("SQLite (*.sqlite *.db)"));
    if (path.isEmpty()) return;
    if (m_store->importSqlite(path))
        statusBar()->showMessage(tr("SQLite-Import erfolgreich: %1").arg(path));
    else
        QMessageBox::warning(this, tr("Import"),
                             tr("SQLite-Import fehlgeschlagen (siehe Fehlerlog)."));
}

void MainWindow::runReportExport()
{

    if (!Auth::mayExport()) {
        m_store->log(LogEntry::System, tr("Export verweigert (nicht angemeldet): Bericht-Export"));
        QMessageBox::information(this, tr("Rechte"), tr("Bitte zuerst anmelden."));
        return;
    }
    ReportDialog dlg(m_store, this);
    dlg.exec();
}

void MainWindow::login()
{
    if (Auth::role() != Auth::None) {
        Auth::logout();
        m_store->log(LogEntry::System, tr("Abmeldung: %1").arg(Auth::userName()));
        retranslateUi();
        return;
    }
    LoginDialog dlg(this);
    if (dlg.exec() == QDialog::Accepted) {
        // zuerst Account-Store, danach Legacy-Bootstrap (Rolle + Default-Passwort)
        bool ok = Auth::loginWithAccount(dlg.name(), dlg.password());
        if (!ok && Auth::accounts().isEmpty())
            ok = Auth::login(dlg.selectedRole(), dlg.name(), dlg.password());
        if (!ok) {
            m_store->log(LogEntry::System, tr("Fehlgeschlagene Anmeldung (falsches Passwort)"));
            QMessageBox::warning(this, tr("Anmeldung"),
                tr("Unbekannter Benutzername oder falsches Passwort."));
            statusBar()->showMessage(tr("Anmeldung fehlgeschlagen."));
            return;
        }
        m_store->log(LogEntry::System,
            tr("Anmeldung: %1 als %2").arg(Auth::userName(),
                Auth::role() == Auth::Admin ? tr("admin") :
                Auth::role() == Auth::Engineer ? tr("technik") : tr("bediener")));
        retranslateUi();
    }
}

void MainWindow::applyTheme()
{
    applyAppTheme(m_dark);   // Schrift, Palette, Style, Stylesheet (siehe theme.h)

    const auto charts = findChildren<QChartView*>();
    for (auto *c : charts)
        c->chart()->setTheme(m_dark ? QChart::ChartThemeDark : QChart::ChartThemeLight);
}

void MainWindow::toggleTheme()
{
    m_dark = m_themeAction->isChecked();
    applyTheme();
}

void MainWindow::toggleFullscreen()
{

    if (isMaximized())
        showNormal();
    else
        showMaximized();
    if (m_fsAction)
        m_fsAction->setChecked(isMaximized());
}

void MainWindow::keyPressEvent(QKeyEvent *e)
{

    if (e->key() == Qt::Key_F && e->modifiers() == Qt::NoModifier) {
        toggleFullscreen();
        e->accept();
        return;
    }
    QMainWindow::keyPressEvent(e);
}

void MainWindow::switchLanguage()
{
    m_english = !m_english;
    if (m_translator) {
        qApp->removeTranslator(m_translator);
        delete m_translator;
        m_translator = nullptr;
    }
    if (m_english) {
        m_translator = new QTranslator(qApp);
        const QString qm = QCoreApplication::applicationDirPath() + QStringLiteral("/app_en.qm");
        if (m_translator->load(qm))
            qApp->installTranslator(m_translator);
        else {
            m_store->log(LogEntry::File,
                QStringLiteral("Übersetzung app_en.qm nicht gefunden - Deutsch bleibt aktiv"));
            delete m_translator;
            m_translator = nullptr;
            m_english = false;
        }
    }
    applyQtTranslation(!m_english);
    retranslateUi();
    statusBar()->showMessage(m_english ? QStringLiteral("Language: English")
                                        : QStringLiteral("Sprache: Deutsch"));
}
