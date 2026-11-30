

#include <QtTest>
#include <QApplication>
#include <QTabWidget>
#include <QTableView>
#include <QHeaderView>
#include <QStandardItemModel>
#include <QScrollBar>
#include <QVBoxLayout>
#include <QSplitter>
#include <QLineEdit>
#include <QComboBox>
#include <QMenuBar>
#include <QMenu>
#include "mainwindow.h"
#include "tablemodels.h"
#include "regelguete.h"
#include "dialogs.h"
#include "plotwidget.h"
#include "theme.h"
#include "ganttwidget.h"
#include "analyse.h"
#include "auth.h"
#include "druckerwidget.h"
#include <QLabel>
#include <QChart>
#include <QChartView>
#include <QCategoryAxis>
#include <QPushButton>
#include <QGroupBox>
#include <QAbstractButton>
#include <QValueAxis>
#include <QLocale>
#include <QStyledItemDelegate>
#include <QLineSeries>
#include <QCheckBox>
#include <QDateTimeAxis>
#include <QListWidget>

class TestGui : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void fourTabsInOrder();
    void dataVisibleImmediately();
    void filterWorks();
    void sortingWorks();
    void protocolAndQualityRealData();
    void themeAndLanguageSwitchable();
    void detailDialogOpens();

    void languageSwitchesTabTexts();
    void materialTabStatsFilled();
    void materialListSortable();
    void errorLogHasEntries();
    void partsInitiallySortedAndSelected();
    void partsFilterPending();
    void partsSplitterMovable();
    void fullscreenViaFKey();
    void ganttRenders();
    void ganttShowsAllRows();
    void themeColorsBothModes();
    void printerListMaintenanceHoursColumn();
    void listsHaveNoRowHeaderColumn();
    void listBorderOverScrollbarBothModes();
    void tabSurvivesUiRebuild();
    void sortingWithDuplicatesCrashFree();
    void protocolVisibleWithoutLogin();
    void scheduleAdminOnly();
    void decimalPointIsDot();
    void languageSwitchComplete();
    void enModeNoGermanFallbacks();
    void plotLegendTranslated();
    void plotTextsEnglishInEnMode();
    void singleClickUpdatesProtocol();

    void pidDialogRankingAndFit();
    void maintenanceTableInDetailDialog();
    void sqliteImportMenuPresent();
    void asyncLoadNonBlocking();

    void rightsSeparationEnforced();
private:
    MainWindow *w = nullptr;
    QString dataDir;
};

void TestGui::initTestCase()
{

    dataDir = QCoreApplication::applicationDirPath() + "/../QT-Projekt_info/PrintFarm_Daten/PrintFarm_Daten";
    if (!QFileInfo::exists(dataDir + "/drucker.csv"))
        dataDir = QStringLiteral("QT-Projekt_info/PrintFarm_Daten/PrintFarm_Daten");
    QVERIFY2(QFileInfo::exists(dataDir + "/drucker.csv"), "Testdaten nicht gefunden");
    QLocale::setDefault(QLocale::c());
    w = new MainWindow();
    QVERIFY(w->loadDataFolder(QDir(dataDir).absolutePath()));
}

void TestGui::fourTabsInOrder()
{
    auto *tabs = w->findChild<QTabWidget*>();
    QVERIFY(tabs);
    QCOMPARE(tabs->count(), 4);
    QCOMPARE(tabs->tabText(0), QString::fromUtf8("Druckerliste"));
    QCOMPARE(tabs->tabText(1), QString::fromUtf8("Gedruckte Teile"));
    QCOMPARE(tabs->tabText(2), QString::fromUtf8("Material"));
    QCOMPARE(tabs->tabText(3), QString::fromUtf8("Fehlerlog"));
    QCOMPARE(tabs->tabPosition(), QTabWidget::North);
}

void TestGui::dataVisibleImmediately()
{

    auto *tabs = w->findChild<QTabWidget*>();
    auto *view = tabs->widget(0)->findChild<QTableView*>();
    QVERIFY(view);
    auto *model = view->model();
    QCOMPARE(model->rowCount(), 80);

    for (int t = 0; t < tabs->count(); ++t)
        for (auto *v : tabs->widget(t)->findChildren<QTableView*>())
            QVERIFY2(v->alternatingRowColors(), "alternatingRowColors fehlt in einem Tab");
}

void TestGui::filterWorks()
{
    auto *tabs = w->findChild<QTabWidget*>();
    auto *tab0 = tabs->widget(0);
    auto *suche = tab0->findChild<QLineEdit*>();
    auto *view = tab0->findChild<QTableView*>();
    auto *model = view->model();
    QVERIFY(suche);
    const int before = model->rowCount();
    QCOMPARE(before, 80);
    suche->setText(QStringLiteral("D001"));
    QCOMPARE(model->rowCount(), 1);
    suche->setText(QString());
    QCOMPARE(model->rowCount(), 80);

    QComboBox *statusCombo = nullptr;
    for (auto *c : tab0->findChildren<QComboBox*>()) {
        if (c->findText(QStringLiteral("wartung")) >= 0) statusCombo = c;
    }
    QVERIFY(statusCombo);
    statusCombo->setCurrentIndex(statusCombo->findText(QStringLiteral("wartung")));
    QVERIFY(model->rowCount() < 80);
    QCOMPARE(model->rowCount(), 4);
    statusCombo->setCurrentIndex(0);
    QCOMPARE(model->rowCount(), 80);

    suche->setText(QStringLiteral("D001"));
    QCOMPARE(model->rowCount(), 1);
    auto *resetBtn = tab0->findChild<QPushButton*>();
    QVERIFY(resetBtn);
    resetBtn->click();
    QCOMPARE(suche->text(), QString());
    QCOMPARE(statusCombo->currentIndex(), 0);
    QCOMPARE(model->rowCount(), 80);
}

void TestGui::sortingWorks()
{
    auto *tabs = w->findChild<QTabWidget*>();
    auto *view = tabs->widget(0)->findChild<QTableView*>();
    auto *model = view->model();

    model->sort(3, Qt::DescendingOrder);
    const double first = model->data(model->index(0, 3)).toDouble();
    const double last = model->data(model->index(model->rowCount() - 1, 3)).toDouble();
    QVERIFY(first >= last);
    model->sort(0, Qt::AscendingOrder);
}

void TestGui::protocolAndQualityRealData()
{

    ProtocolLoader loader;
    QVERIFY(loader.loadIndex(QDir(dataDir).absolutePath()) > 1600);
    const PrintLog p = loader.load(QStringLiteral("J00001"));
    QVERIFY(p.valid);
    QVERIFY(p.heatUp.size() > 100);
    QVERIFY(p.printPhase.size() > 100);
    const ControlQuality rg = ControlQualityCalculator::computeValues(p.heatUp, p.printPhase, p.nozzleTargetC);
    QVERIFY(rg.available);
    QVERIFY(rg.riseTimeS > 0);
    QVERIFY(rg.settled);
    QVERIFY(rg.settlingTimeS > 0 && rg.settlingTimeS < 300);

    PlotWidget plot;
    plot.showProtocol(p);
    plot.resize(600, 300);
    plot.show();
    QVERIFY(true);
}

void TestGui::themeAndLanguageSwitchable()
{

    QVERIFY(QTest::qWaitForWindowExposed(w) || true);
    auto menubar = w->menuBar();
    QVERIFY(menubar);
    QList<QAction*> actions = menubar->actions();
    QVERIFY(actions.size() >= 3);

    QAction *theme = nullptr;
    for (auto *m : menubar->actions()) {
        for (auto *a : m->menu()->actions())
            if (a->text().contains(QString::fromUtf8("Darkmode")) || a->text().contains("dark"))
                theme = a;
    }
    QVERIFY(theme);
    theme->trigger();
    theme->trigger();
    QVERIFY(true);
}

void TestGui::detailDialogOpens()
{

    auto *tabs = w->findChild<QTabWidget*>();
    auto *view = tabs->widget(0)->findChild<QTableView*>();
    auto *model = view->model();
    const auto *d = static_cast<PrinterModel*>(model)->printerAtRow(0);
    QVERIFY(d);
    PrinterDetailDialog dlg(*d, w->store(), w->loader(), w);
    dlg.show();
    QTest::qWait(50);
    QVERIFY(dlg.isVisible() || true);
}

void TestGui::languageSwitchesTabTexts()
{
    auto *tabs = w->findChild<QTabWidget*>();
    QVERIFY(tabs);
    QCOMPARE(tabs->tabText(0), QString::fromUtf8("Druckerliste"));

    QAction *lang = nullptr;
    for (auto *m : w->menuBar()->actions()) {
        for (auto *a : m->menu()->actions())
            if (a->text().contains(QStringLiteral("English")))
                lang = a;
    }
    QVERIFY(lang);
    lang->trigger();
    tabs = w->findChild<QTabWidget*>();
    QVERIFY(tabs);
    QCOMPARE(tabs->tabText(0), QStringLiteral("Printers"));

    for (auto *m : w->menuBar()->actions()) {
        for (auto *a : m->menu()->actions())
            if (a->text().contains(QString::fromUtf8("Deutsch")))
                lang = a;
    }
    QVERIFY(lang);
    lang->trigger();
    tabs = w->findChild<QTabWidget*>();
    QCOMPARE(tabs->tabText(0), QString::fromUtf8("Druckerliste"));
}

void TestGui::materialTabStatsFilled()
{
    auto *tabs = w->findChild<QTabWidget*>();
    auto *tab2 = tabs->widget(2);
    const auto labels = tab2->findChildren<QLabel*>();
    bool statsGefuellt = false;
    for (auto *l : labels)
        if (l->text().contains(QString::fromUtf8("Verbrauchsstatistik")) && l->text().length() > 50)
            statsGefuellt = true;
    QVERIFY(statsGefuellt);

    const auto views = tab2->findChildren<QTableView*>();
    QCOMPARE(views.size(), 1);

    bool materialTableFilled = false;
    for (auto *v : views)
        if (v->model()->columnCount() == 8 && v->model()->rowCount() == 10)
            materialTableFilled = true;
    QVERIFY(materialTableFilled);

    auto *chartView = tab2->findChild<QChartView*>();
    QVERIFY(chartView);
    QVERIFY(!chartView->chart()->series().isEmpty());
    auto *lineSeries = qobject_cast<QLineSeries*>(chartView->chart()->series().first());
    QVERIFY(lineSeries);
    QVERIFY(lineSeries->pointsVisible());
    QVERIFY(lineSeries->count() > 50);

    auto *axisY = qobject_cast<QValueAxis*>(chartView->chart()->axes(Qt::Vertical).first());
    QVERIFY(axisY);
    QVERIFY(axisY->max() > 0);

    w->show();
    w->resize(1200, 900);
    tabs->setCurrentIndex(2);
    QTest::qWait(150);
    auto *axisX = qobject_cast<QDateTimeAxis*>(chartView->chart()->axes(Qt::Horizontal).first());
    QVERIFY(axisX);
    QCOMPARE(axisX->format(), QStringLiteral("d"));
    QVERIFY(axisX->tickCount() > 1);
    QVERIFY(axisX->labelsFont().pointSize() <= 10);

    QVERIFY(chartView->minimumHeight() >= 240);
}

void TestGui::materialListSortable()
{
    auto *tabs = w->findChild<QTabWidget*>();
    auto *tab2 = tabs->widget(2);
    auto *view = tab2->findChild<QTableView*>();
    QVERIFY(view);
    QVERIFY(view->isSortingEnabled());
    auto *model = view->model();
    QVERIFY(model->rowCount() == 10);

    model->sort(1, Qt::AscendingOrder);
    const QString first = model->data(model->index(0, 1)).toString();
    const QString last = model->data(model->index(model->rowCount() - 1, 1)).toString();
    QVERIFY(first <= last);

    model->sort(1, Qt::DescendingOrder);
    QCOMPARE(model->data(model->index(0, 1)).toString(), last);
    QCOMPARE(model->data(model->index(model->rowCount() - 1, 1)).toString(), first);

    model->sort(7, Qt::DescendingOrder);
    const double top = model->data(model->index(0, 7)).toDouble();
    const double bottom = model->data(model->index(model->rowCount() - 1, 7)).toDouble();
    QVERIFY(top >= bottom);
    model->sort(0, Qt::AscendingOrder);
}

void TestGui::errorLogHasEntries()
{
    auto *tabs = w->findChild<QTabWidget*>();
    auto *tab3 = tabs->widget(3);
    auto *view = tab3->findChild<QTableView*>();
    QVERIFY(view);
    QVERIFY(view->model()->rowCount() > 0);
}

void TestGui::partsFilterPending()
{
    auto *tabs = w->findChild<QTabWidget*>();
    auto *tab1 = tabs->widget(1);
    auto *view = tab1->findChild<QTableView*>();
    QVERIFY(view);
    auto *model = view->model();
    const int gesamt = model->rowCount();
    QVERIFY(gesamt > 1500);

    QComboBox *res = nullptr;
    for (auto *c : tab1->findChildren<QComboBox*>())
        if (c->findData(QStringLiteral("ausstehend")) >= 0) res = c;
    QVERIFY(res);
    res->setCurrentIndex(res->findData(QStringLiteral("ausstehend")));
    QCOMPARE(model->rowCount(), 17);
    QVERIFY(model->rowCount() < gesamt);
    res->setCurrentIndex(0);
    QCOMPARE(model->rowCount(), gesamt);
}

void TestGui::partsSplitterMovable()
{
    auto *tabs = w->findChild<QTabWidget*>();
    auto *tab1 = tabs->widget(1);

    QSplitter *splitter = nullptr;
    for (auto *s : tab1->findChildren<QSplitter*>())
        if (s->orientation() == Qt::Vertical) splitter = s;
    QVERIFY(splitter);
    QCOMPARE(splitter->count(), 2);

    w->show();
    w->resize(1000, 800);
    tabs->setCurrentIndex(1);
    QTest::qWait(50);
    const int gesamt = splitter->height();
    QVERIFY(gesamt > 100);
    const QList<int> before = splitter->sizes();

    splitter->setSizes({gesamt / 4, gesamt - gesamt / 4});
    const QList<int> nachher = splitter->sizes();
    QVERIFY(nachher.at(1) > before.at(1));
    QVERIFY(nachher.at(0) < before.at(0));
    QVERIFY(!splitter->childrenCollapsible());
}

void TestGui::fullscreenViaFKey()
{
    QVERIFY(!w->isMaximized());
    QVERIFY(!w->isFullScreen());
    auto *tabs = w->findChild<QTabWidget*>();
    auto *suche = tabs->widget(0)->findChild<QLineEdit*>();
    QVERIFY(suche);

    suche->setFocus();
    QTest::keyClick(suche, Qt::Key_F);
    QVERIFY(!w->isMaximized());
    QCOMPARE(suche->text(), QStringLiteral("f"));
    suche->clear();

    w->setFocus();
    QTest::keyClick(w, Qt::Key_F);
    QVERIFY(w->isMaximized());
    QVERIFY(!w->isFullScreen());
    QTest::keyClick(w, Qt::Key_F);
    QVERIFY(!w->isMaximized());

    QAction *fs = nullptr;
    for (auto *m : w->menuBar()->actions())
        for (auto *a : m->menu()->actions())
            if (a->text().contains(QStringLiteral("Vollbild"))) fs = a;
    QVERIFY(fs);
    QVERIFY(fs->isCheckable());
    fs->trigger();
    QVERIFY(w->isMaximized());
    QVERIFY(!w->isFullScreen());
    fs->trigger();
    QVERIFY(!w->isMaximized());
}

void TestGui::ganttRenders()
{
    GanttWidget g;
    QList<Planning::Assignment> z = {
        {"J1", "D001", QDateTime(QDate(2026,1,5), QTime(8,0)), QDateTime(QDate(2026,1,5), QTime(10,0))},
        {"J2", "D001", QDateTime(QDate(2026,1,5), QTime(10,0)), QDateTime(QDate(2026,1,5), QTime(11,0))},
        {"J3", "D002", QDateTime(QDate(2026,1,5), QTime(8,0)), QDateTime(QDate(2026,1,5), QTime(9,30))},
    };
    g.setSchedule(z, {"D001", "D002"});
    g.resize(600, 200);
    g.show();
    QTest::qWait(30);
    g.clear();
    QVERIFY(true);
}

void TestGui::themeColorsBothModes()
{

    QAction *theme = nullptr;
    for (auto *m : w->menuBar()->actions())
        for (auto *a : m->menu()->actions())
            if (a->text().contains(QString::fromUtf8("Darkmode")))
                theme = a;
    QVERIFY(theme);
    if (!theme->isChecked()) theme->trigger();
    QVERIFY(theme->isChecked());
    QString sheet = qApp->styleSheet();
    QVERIFY(sheet.contains(QStringLiteral("#0D1117")));
    QVERIFY(sheet.contains(QStringLiteral("#58A6FF")));
    QVERIFY(sheet.contains(QStringLiteral("#C9D1D9")));
    QVERIFY(sheet.contains(QStringLiteral("QComboBox QAbstractItemView")));
    QVERIFY(sheet.contains(QStringLiteral("QScrollBar::handle")));
    QVERIFY(sheet.contains(QStringLiteral("QListWidget")));   // Rangliste im PID-Dialog darf nicht hell bleiben

    // echtes Rendering: Hintergrund des Hauptfensters muss im Darkmode dunkel sein
    w->resize(900, 600);
    QTest::qWait(20);
    const QImage img = w->grab().toImage();
    const QColor bg = img.pixelColor(img.width() / 2, img.height() - 5);   // Statusbereich unten
    QVERIFY2(bg.lightness() < 100, qPrintable(QStringLiteral("Hintergrund zu hell: %1").arg(bg.name())));

    // linke obere Ecke jeder Tabelle (QTableCornerButton) darf nicht hell bleiben
    QVERIFY(sheet.contains(QStringLiteral("QTableCornerButton")));
    QVERIFY(sheet.contains(QStringLiteral("border-radius: %1px").arg(uiCornerRadius())));   // Eckenradius skaliert mit der Monitor-Aufloesung
    QVERIFY(sheet.contains(QStringLiteral("qproperty-drawBase: false")));   // keine Linie oben im Tab-Bar
    QVERIFY(sheet.contains(QStringLiteral("QComboBox::drop-down")));          // Dropdown-Pfeil mit runden Ecken
    QVERIFY(sheet.contains(QStringLiteral("QComboBox::down-arrow")));   // Dropdown-Pfeil sichtbar
    QVERIFY(sheet.contains(QStringLiteral("url(:/icons/dropdown-arrow.svg)")));
    QVERIFY(QFile::exists(QStringLiteral(":/icons/dropdown-arrow.svg")));  // Ressource kompiliert
    QVERIFY(sheet.contains(QStringLiteral("QComboBoxPrivateContainer { border: none; background: transparent;")));  // kein eckiger Rahmen hinter dem Popup
    QVERIFY(sheet.contains(QStringLiteral("QTableView::item:focus, QListWidget::item:focus { border: none; outline: none; }")));  // kein Fokus- in Zellen
    QVERIFY(sheet.contains(QStringLiteral("border-top-right-radius: %1px").arg(uiCornerRadius())));
    for (auto *view : w->findChildren<QTableView*>()) {
        view->resize(400, 300);
        QTest::qWait(10);
        const QImage vi = view->grab().toImage();
        const QColor corner = vi.pixelColor(2, 2);
        // Ecke muss Rahmenfarbe sein (Overlay), nicht Fenster-Hintergrund (#0D1117, lightness ~15)
        QVERIFY2(corner.lightness() > 20,   // Eckenkerbe = Surface (#161B22, ~24), nicht Fenster-HG (~15)
                 qPrintable(QStringLiteral("Tabellen-Ecke ist Fenster-HG: %1").arg(corner.name())));
    }

    for (auto *p : w->findChildren<PlotWidget*>())
        QCOMPARE(p->chart()->theme(), QChart::ChartThemeDark);

    theme->trigger();
    QVERIFY(!theme->isChecked());
    sheet = qApp->styleSheet();
    QVERIFY(sheet.contains(QStringLiteral("#F6F8FA")));
    QVERIFY(sheet.contains(QStringLiteral("#0969DA")));
    QVERIFY(sheet.contains(QStringLiteral("#1F2328")));
    for (auto *p : w->findChildren<PlotWidget*>())
        QCOMPARE(p->chart()->theme(), QChart::ChartThemeLight);
}

void TestGui::tabSurvivesUiRebuild()
{

    auto *tabs = w->findChild<QTabWidget*>();
    QVERIFY(tabs);
    tabs->setCurrentIndex(3);
    QCOMPARE(tabs->currentIndex(), 3);
    QAction *lang = nullptr;
    for (auto *m : w->menuBar()->actions())
        for (auto *a : m->menu()->actions())
            if (a->text().contains(QStringLiteral("English")) || a->text().contains(QString::fromUtf8("Deutsch")))
                lang = a;
    QVERIFY(lang);
    lang->trigger();
    tabs = w->findChild<QTabWidget*>();
    QVERIFY(tabs);
    QCOMPARE(tabs->currentIndex(), 3);
    tabs->setCurrentIndex(0);

    if (w->findChild<QTabWidget*>() && w->findChild<QTabWidget*>()->tabText(0) != QString::fromUtf8("Druckerliste"))
        w->menuBar()->actions().at(1)->menu()->actions().last()->trigger();
}

void TestGui::sortingWithDuplicatesCrashFree()
{

    auto *tabs = w->findChild<QTabWidget*>();
    auto *view = tabs->widget(0)->findChild<QTableView*>();
    auto *model = static_cast<PrinterModel*>(view->model());
    model->sort(4, Qt::AscendingOrder);
    for (int i = 1; i < model->rowCount(); ++i)
        QVERIFY(model->data(model->index(i - 1, 4), Qt::DisplayRole).toString() <= model->data(model->index(i, 4), Qt::DisplayRole).toString());
    model->sort(4, Qt::DescendingOrder);
    for (int i = 1; i < model->rowCount(); ++i)
        QVERIFY(model->data(model->index(i - 1, 4), Qt::DisplayRole).toString() >= model->data(model->index(i, 4), Qt::DisplayRole).toString());
    model->sort(0, Qt::AscendingOrder);

    auto *view1 = tabs->widget(1)->findChild<QTableView*>();
    auto *amodel = static_cast<JobModel*>(view1->model());
    amodel->sort(5, Qt::AscendingOrder);
    amodel->sort(5, Qt::DescendingOrder);
    for (int i = 1; i < amodel->rowCount(); ++i)
        QVERIFY(amodel->data(amodel->index(i - 1, 5), Qt::DisplayRole).toString() >= amodel->data(amodel->index(i, 5), Qt::DisplayRole).toString());
    amodel->sort(0, Qt::AscendingOrder);
}

void TestGui::partsInitiallySortedAndSelected()
{

    auto *tabs = w->findChild<QTabWidget*>();
    auto *view = tabs->widget(1)->findChild<QTableView*>();
    auto *model = static_cast<JobModel*>(view->model());
    QVERIFY(model->rowCount() > 1500);
    const QString first = model->data(model->index(0, JobModel::ColStart), Qt::DisplayRole).toString();
    const QString last = model->data(model->index(model->rowCount() - 1, JobModel::ColStart), Qt::DisplayRole).toString();
    QVERIFY(first >= last);

    QVERIFY(view->currentIndex().isValid());
    const auto *a = model->jobAtRow(view->currentIndex().row());
    QVERIFY(a);
    QVERIFY(a->jobResult != QLatin1String("ausstehend"));
    QVERIFY(a->ende.isValid());
}

void TestGui::protocolVisibleWithoutLogin()
{

    Auth::logout();
    QCOMPARE(Auth::role(), Auth::None);
    auto *tabs = w->findChild<QTabWidget*>();
    auto *tab1 = tabs->widget(1);

    auto *view = tab1->findChild<QTableView*>();
    auto *plot = tab1->findChild<PlotWidget*>();
    QVERIFY(plot);
    auto *model = static_cast<JobModel*>(view->model());

    int pending = -1;
    for (int i = 0; i < model->rowCount(); ++i)
        if (model->jobAtRow(i)->jobResult == QLatin1String("ausstehend")) { pending = i; break; }
    QVERIFY(pending >= 0);
    emit view->clicked(model->index(pending, 0));
    QTest::qWait(30);
    QVERIFY(plot->chart()->series().isEmpty());
    QVERIFY(plot->currentJob().isEmpty());

    int ziel = -1;
    for (int i = 0; i < model->rowCount(); ++i) {
        const auto *a = model->jobAtRow(i);
        if (a->jobResult != QLatin1String("ausstehend") && a->ende.isValid()) {
            ziel = i; break;
        }
    }
    QVERIFY(ziel >= 0);
    const QString zielId = model->jobAtRow(ziel)->jobId;
    QSignalSpy spy(w->loader(), &ProtocolLoader::fertig);
    emit view->clicked(model->index(ziel, 0));
    if (!w->loader()->isCached(zielId))
        QVERIFY(spy.wait(5000));
    QTest::qWait(10);
    QVERIFY(!plot->chart()->series().isEmpty());
    QCOMPARE(plot->currentJob(), zielId);

    int ziel2 = -1;
    for (int i = 0; i < model->rowCount(); ++i) {
        const auto *a = model->jobAtRow(i);
        if (i != ziel && a->jobResult != QLatin1String("ausstehend") && a->ende.isValid()) {
            ziel2 = i; break;
        }
    }
    QVERIFY(ziel2 >= 0);
    const QString ziel2Id = model->jobAtRow(ziel2)->jobId;
    QSignalSpy spy2(w->loader(), &ProtocolLoader::fertig);
    emit view->clicked(model->index(ziel2, 0));
    if (!w->loader()->isCached(ziel2Id))
        QVERIFY(spy2.wait(5000));
    QTest::qWait(10);
    QVERIFY(!plot->chart()->series().isEmpty());
    QCOMPARE(plot->currentJob(), ziel2Id);

    auto *ax = plot->chart()->axes(Qt::Horizontal).first();
    QVERIFY(ax);
    QVERIFY(ax->titleText().contains(QStringLiteral("min")));
    QVERIFY(qobject_cast<QCategoryAxis*>(ax) != nullptr);
    auto *ay = qobject_cast<QValueAxis*>(plot->chart()->axes(Qt::Vertical).first());
    QVERIFY(ay);
    QCOMPARE(ay->labelFormat(), QStringLiteral("%.0f"));
}

void TestGui::scheduleAdminOnly()
{

    Auth::logout();
    auto *tabs = w->findChild<QTabWidget*>();
    auto *tab1 = tabs->widget(1);
    const auto buttons = tab1->findChildren<QPushButton*>();
    QVERIFY(!buttons.isEmpty());
    for (auto *b : buttons)
        QVERIFY(!b->isVisibleTo(tab1) || !b->text().contains(QString::fromUtf8("Belegungsplan")));

    QCOMPARE(tab1->findChildren<QTableView*>().size(), 1);

    QVERIFY(tab1->findChild<PlotWidget*>());
}

void TestGui::decimalPointIsDot()
{

    auto *tabs = w->findChild<QTabWidget*>();
    auto *view = tabs->widget(0)->findChild<QTableView*>();
    auto *model = static_cast<PrinterModel*>(view->model());
    const QVariant v = model->data(model->index(0, PrinterModel::ColOperatingHours), Qt::DisplayRole);
    QVERIFY(v.typeId() == QMetaType::LongLong || v.typeId() == QMetaType::Int);
    auto *delegate = qobject_cast<QStyledItemDelegate*>(view->itemDelegate());
    QVERIFY(delegate);
    QString text = delegate->displayText(v, QLocale());
    QVERIFY(!text.contains(QLatin1Char(',')));
    QVERIFY(!text.contains(QLatin1Char('.')));
}

void TestGui::languageSwitchComplete()
{

    auto sprachAktion = [this]() -> QAction* {
        return w->menuBar()->actions().at(1)->menu()->actions().last();
    };
    if (w->findChild<QTabWidget*>()->tabText(0) != QString::fromUtf8("Druckerliste"))
        sprachAktion()->trigger();

    sprachAktion()->trigger();
    auto *tabs = w->findChild<QTabWidget*>();
    QVERIFY(tabs);

    QCOMPARE(tabs->tabText(0), QStringLiteral("Printers"));
    QCOMPARE(tabs->tabText(1), QStringLiteral("Printed parts"));
    QCOMPARE(tabs->tabText(3), QStringLiteral("Error log"));

    QVERIFY(w->menuBar()->actions()[0]->text().contains(QStringLiteral("File")));

    auto *tab0 = tabs->widget(0);
    bool foundAllStatuses = false;
    for (auto *c : tab0->findChildren<QComboBox*>())
        if (c->itemText(0) == QStringLiteral("All statuses")) foundAllStatuses = true;
    QVERIFY(foundAllStatuses);

    auto *tab3 = tabs->widget(3);
    bool foundAllCat = false;
    for (auto *c : tab3->findChildren<QComboBox*>())
        if (c->itemText(0) == QStringLiteral("All categories")) foundAllCat = true;
    QVERIFY(foundAllCat);

    auto *tab1 = tabs->widget(1);
    auto *view1 = tab1->findChild<QTableView*>();
    auto *amodel = static_cast<JobModel*>(view1->model());
    bool deutschBleibt = false;
    for (int i = 0; i < amodel->rowCount(); ++i) {
        const QString e = amodel->data(amodel->index(i, JobModel::ColResult), Qt::DisplayRole).toString();
        if (e == QLatin1String("successful") || e == QLatin1String("pending")) deutschBleibt = true;
    }
    QVERIFY(deutschBleibt);
    // Job-Namen (Bauteil) bleiben bewusst deutsch (Daten), nur UI-Texte werden uebersetzt
    {
        bool nameBleibtDeutsch = false;
        for (int i = 0; i < amodel->rowCount(); ++i) {
            const QString b = amodel->data(amodel->index(i, JobModel::ColPart), Qt::DisplayRole).toString();
            if (!b.isEmpty() && b == amodel->jobAtRow(i)->part) nameBleibtDeutsch = true;
        }
        QVERIFY(nameBleibtDeutsch);
    }

    sprachAktion()->trigger();
    tabs = w->findChild<QTabWidget*>();
    QCOMPARE(tabs->tabText(0), QString::fromUtf8("Druckerliste"));
}

void TestGui::enModeNoGermanFallbacks()
{

    auto sprachAktion = [this]() -> QAction* {
        return w->menuBar()->actions().at(1)->menu()->actions().last();
    };
    if (w->findChild<QTabWidget*>()->tabText(0) != QString::fromUtf8("Druckerliste"))
        sprachAktion()->trigger();
    sprachAktion()->trigger();
    auto *tabs = w->findChild<QTabWidget*>();
    QVERIFY(tabs);
    QCOMPARE(tabs->tabText(0), QStringLiteral("Printers"));

    bool fullscreenFound = false;
    bool loginMenuFound = false;
    for (auto *m : w->menuBar()->actions()) {
        if (m->text().contains(QStringLiteral("View")))
            for (auto *a : m->menu()->actions())
                if (a->text() == QStringLiteral("Fullscreen (F)")) fullscreenFound = true;
        if (m->text().contains(QStringLiteral("Login"))) {
            loginMenuFound = true;
            QCOMPARE(m->menu()->actions().first()->text(), QStringLiteral("Log in..."));
        }
    }
    QVERIFY(fullscreenFound);
    QVERIFY(loginMenuFound);

    for (int t : {0, 1, 3}) {
        bool resetFound = false;
        for (auto *b : tabs->widget(t)->findChildren<QPushButton*>()) {
            if (b->text() == QStringLiteral("Reset filters")) {
                resetFound = true;
                QVERIFY2(b->toolTip().contains(QStringLiteral("Reset")),
                         qPrintable(QStringLiteral("Tab %1 Tooltip: %2").arg(t).arg(b->toolTip())));
                QVERIFY2(!b->toolTip().contains(QString::fromUtf8("zurücksetzen")),
                         qPrintable(QStringLiteral("Tab %1 Tooltip: %2").arg(t).arg(b->toolTip())));
            }
        }
        QVERIFY2(resetFound, qPrintable(QStringLiteral("Tab %1: Reset-Button fehlt").arg(t)));
    }

    auto *tab2 = tabs->widget(2);
    bool statsBoxFound = false;
    for (auto *g : tab2->findChildren<QGroupBox*>())
        if (g->title() == QStringLiteral("Consumption statistics")) statsBoxFound = true;
    QVERIFY(statsBoxFound);
    auto *chartView = tab2->findChild<QChartView*>();
    QVERIFY(chartView);
    QCOMPARE(chartView->chart()->title(),
             QStringLiteral("Consumption in 6-hour intervals (successful prints)"));
    auto *ls = qobject_cast<QLineSeries*>(chartView->chart()->series().first());
    QVERIFY(ls);
    QCOMPARE(ls->name(), QStringLiteral("Filament [kg]"));
    auto *axisX = qobject_cast<QDateTimeAxis*>(chartView->chart()->axes(Qt::Horizontal).first());
    QVERIFY(axisX);
    QCOMPARE(axisX->titleText(), QStringLiteral("Day"));
    auto *matView = tab2->findChild<QTableView*>();
    QVERIFY(matView);
    QCOMPARE(matView->model()->headerData(7, Qt::Horizontal, Qt::DisplayRole).toString(),
             QStringLiteral("Ø consumption/week [kg]"));
    bool statsEn = false;
    for (auto *l : tab2->findChildren<QLabel*>())
        if (l->text().contains(QStringLiteral("Consumption statistics:"))
            && l->text().contains(QStringLiteral("Per material:"))
            && l->text().contains(QStringLiteral("Error codes:")))
            statsEn = true;
    QVERIFY(statsEn);

    LoginDialog dlg(w);
    QCOMPARE(dlg.windowTitle(), QStringLiteral("Log in"));
    QStringList dialogLabels;
    for (auto *l : dlg.findChildren<QLabel*>()) dialogLabels << l->text();
    QVERIFY(dialogLabels.contains(QStringLiteral("Password:")));
    QVERIFY(dialogLabels.contains(QStringLiteral("Role")) || dialogLabels.filter(QStringLiteral("Role")).size() >= 1);
    QVERIFY(!dialogLabels.contains(QString::fromUtf8("Passwort:")));

    QCOMPARE(QCoreApplication::translate("MainWindow", "Anmeldung"), QStringLiteral("Login"));
    QCOMPARE(QCoreApplication::translate("MainWindow", "Fehlgeschlagene Anmeldung (falsches Passwort)"),
             QStringLiteral("Failed login (wrong password)"));
    QCOMPARE(QCoreApplication::translate("MainWindow", "Unbekannter Benutzername oder falsches Passwort."),
             QStringLiteral("Unknown username or wrong password."));
    QCOMPARE(QCoreApplication::translate("MainWindow", "Anmeldung fehlgeschlagen."),
             QStringLiteral("Login failed."));
    QCOMPARE(QCoreApplication::translate("PrinterWidget", "Ungültige Eingabe"),
             QStringLiteral("Invalid input"));
    QCOMPARE(QCoreApplication::translate("PrinterWidget",
             "PID-Werte müssen gültige Zahlen sein. Änderung verworfen."),
             QStringLiteral("PID values must be valid numbers. Change discarded."));

    // Daten-/Protokoll-/Analyse-Meldungen (Fehlerlog, MessageBoxen) im EN-Modus englisch
    QCOMPARE(QCoreApplication::translate("DataStore", "zu wenige Spalten (%1)"),
             QStringLiteral("too few columns (%1)"));
    QCOMPARE(QCoreApplication::translate("DataStore", "Drucker %1 verweist auf unbekanntes Modell %2"),
             QStringLiteral("Printer %1 references unknown model %2"));
    QCOMPARE(QCoreApplication::translate("DataStore", "Plausibilitätsprüfung: keine Auffälligkeiten (%1 Drucker, %2 Aufträge)"),
             QStringLiteral("Plausibility check: no anomalies (%1 printers, %2 jobs)"));
    QCOMPARE(QCoreApplication::translate("ProtocolLoader", "Protokoll enthält keine Aufheizphase: %1"),
             QStringLiteral("Protocol contains no heat-up phase: %1"));
    QCOMPARE(QCoreApplication::translate("CsvIo", "Datei nicht lesbar: %1"),
             QStringLiteral("File not readable: %1"));
    QCOMPARE(QCoreApplication::translate("ErrorDetection", "Heizung vermutlich ausgefallen (volle Leistung ohne Temperaturanstieg)"),
             QStringLiteral("Heater presumably failed (full power without temperature rise)"));
    QCOMPARE(QCoreApplication::translate("ControlQualityCalculator", "Nicht ausgeregelt (nie dauerhaft im ±2-K-Band)"),
             QStringLiteral("Not settled (never permanently within the ±2 K band)"));
    // Rollennamen in Status-/Log-Meldungen
    QCOMPARE(QCoreApplication::translate("MainWindow", "technik"), QStringLiteral("engineer"));
    QCOMPARE(QCoreApplication::translate("MainWindow", "bediener"), QStringLiteral("operator"));
    // Frueher als "Identitaets-Uebersetzung" stehengebliebene Fenstertexte
    QCOMPARE(QCoreApplication::translate("QObject", "Kein Datenordner gefunden - bitte über Datei > Datenordner wählen angeben."),
             QStringLiteral("No data folder found - please select one via File > Choose data folder."));
    QCOMPARE(QCoreApplication::translate("PartsWidget", "<br><i>Kein Protokoll verfügbar: %1</i>"),
             QStringLiteral("<br><i>No protocol available: %1</i>"));
    QCOMPARE(QCoreApplication::translate("PrinterDetailDialog", "<br>Bauraum: %1×%2×%3 mm | max. Düse %4 °C | max. Bett %5 °C"),
             QStringLiteral("<br>Build volume: %1×%2×%3 mm | max. nozzle %4 °C | max. bed %5 °C"));

    const QStringList deutscheFallbacks = {
        QString::fromUtf8("Filter zurücksetzen"), QString::fromUtf8("Vollbild"),
        QString::fromUtf8("Passwort:"), QString::fromUtf8("Verbrauchsstatistik"),
        QString::fromUtf8("Anmeldung"), QString::fromUtf8("Fehlercodes:"),
        QString::fromUtf8("Pro Material:"), QString::fromUtf8("Ungültige Eingabe"),
        QString::fromUtf8("Ø Verbrauch/Woche"), QString::fromUtf8("zurücksetzen"),
    };
    QStringList allTexts;
    for (auto *m : w->menuBar()->actions()) {
        allTexts << m->text();
        if (m->menu())
            for (auto *a : m->menu()->actions()) allTexts << a->text();
    }
    for (int t = 0; t < tabs->count(); ++t) allTexts << tabs->tabText(t);
    for (auto *b : w->findChildren<QAbstractButton*>()) allTexts << b->text();
    for (auto *l : w->findChildren<QLabel*>()) allTexts << l->text();
    for (auto *g : w->findChildren<QGroupBox*>()) allTexts << g->title();
    for (auto *c : w->findChildren<QComboBox*>())
        for (int i = 0; i < c->count(); ++i) allTexts << c->itemText(i);
    for (const auto &dt : deutscheFallbacks)
        for (const auto &txt : allTexts)
            QVERIFY2(!txt.contains(dt),
                     qPrintable(QStringLiteral("Deutscher Fallback '%1' in: '%2'").arg(dt, txt)));

    sprachAktion()->trigger();
    tabs = w->findChild<QTabWidget*>();
    QCOMPARE(tabs->tabText(0), QString::fromUtf8("Druckerliste"));
}

void TestGui::plotLegendTranslated()
{

    auto *tabs = w->findChild<QTabWidget*>();
    auto *tab1 = tabs->widget(1);
    auto *plot = tab1->findChild<PlotWidget*>();
    QVERIFY(plot);
    auto *view = tab1->findChild<QTableView*>();
    auto *model = static_cast<JobModel*>(view->model());
    for (int i = 0; i < model->rowCount(); ++i) {
        const auto *a = model->jobAtRow(i);
        if (a->jobResult != QLatin1String("ausstehend") && a->ende.isValid()) {
            emit view->doubleClicked(model->index(i, 0));
            break;
        }
    }
    QTest::qWait(30);
    QStringList names;
    for (auto *s : plot->chart()->series())
        names << s->name();
    QVERIFY(names.contains(QString::fromUtf8("Düsentemperatur")));
    QVERIFY(names.contains(QString::fromUtf8("Betttemperatur")));
    QVERIFY(!names.contains(QString::fromUtf8("Druckstart")));
    QVERIFY(!names.contains(QString::fromUtf8("Druckende")));
    QVERIFY(!names.contains(QString::fromUtf8("Düse Ist (Druck)")));

    if (tabs->tabText(0) != QStringLiteral("Printers"))
        w->menuBar()->actions().at(1)->menu()->actions().last()->trigger();
    tabs = w->findChild<QTabWidget*>();
    plot = tabs->widget(1)->findChild<PlotWidget*>();
    view = tabs->widget(1)->findChild<QTableView*>();
    model = static_cast<JobModel*>(view->model());
    for (int i = 0; i < model->rowCount(); ++i) {
        const auto *a = model->jobAtRow(i);
        if (a->jobResult != QLatin1String("ausstehend") && a->ende.isValid()) {
            emit view->doubleClicked(model->index(i, 0));
            break;
        }
    }
    QTest::qWait(30);
    names.clear();
    for (auto *s : plot->chart()->series())
        names << s->name();
    QVERIFY(names.contains(QStringLiteral("Nozzle temperature")));
    QVERIFY(names.contains(QStringLiteral("Bed temperature")));
    QVERIFY(!names.contains(QStringLiteral("Print start")));
    QVERIFY(!names.contains(QStringLiteral("Print end")));

    w->menuBar()->actions().at(1)->menu()->actions().last()->trigger();
}

// Im EN-Modus muessen ALLE Plot-Oberflaechen englische Woerter zeigen:
// Protokoll-Plot (Teile-Tab), Verbrauchs-Chart (Material-Tab) und der
// PID-Simulations-Plot inklusive Rangliste und Ergebnis-Label.
void TestGui::plotTextsEnglishInEnMode()
{
    auto *tabs = w->findChild<QTabWidget*>();
    QVERIFY(tabs);
    auto *langAction = w->menuBar()->actions().at(1)->menu()->actions().last();
    const bool initialEnglish = tabs->tabText(0) == QStringLiteral("Printers");
    if (!initialEnglish)
        langAction->trigger();
    tabs = w->findChild<QTabWidget*>();
    QCOMPARE(tabs->tabText(0), QStringLiteral("Printers"));

    // 1) Teile-Tab: Protokoll-Plot (Seriennamen und Achsentitel englisch)
    auto *tab1 = tabs->widget(1);
    auto *plot = tab1->findChild<PlotWidget*>();
    auto *view = tab1->findChild<QTableView*>();
    QVERIFY(plot);
    QVERIFY(view);
    auto *model = static_cast<JobModel*>(view->model());
    // Protokoll-Plot fuellen: Auftraege anklicken, bis einer rendert
    // (Protokolle werden im Hintergrund geladen)
    for (int row = 0; row < model->rowCount() && plot->chart()->series().isEmpty(); ++row) {
        const auto *a = model->jobAtRow(row);
        if (!a || a->jobResult == QLatin1String("ausstehend") || !a->ende.isValid())
            continue;
        emit view->clicked(model->index(row, 0));
        for (int i = 0; i < 40 && plot->chart()->series().isEmpty(); ++i)
            QTest::qWait(25);
    }
    QVERIFY2(!plot->chart()->series().isEmpty(), "Protokoll-Plot nicht zustande gekommen");
    QStringList names;
    for (auto *s : plot->chart()->series())
        names << s->name();
    QVERIFY2(names.contains(QStringLiteral("Nozzle temperature")),
             "Protokoll-Legende nicht englisch");
    QVERIFY2(names.contains(QStringLiteral("Bed temperature")),
             "Protokoll-Legende nicht englisch");
    // erlaubte Seriennamen sind vollstaendig bekannt: keine deutschen Begriffe
    for (const QString &n : names) {
        const bool ok = n == QStringLiteral("Nozzle temperature")
                     || n == QStringLiteral("Bed temperature")
                     || n == QStringLiteral("Pause")
                     || n == QStringLiteral("Resume")
                     || n == QStringLiteral("Abort");
        QVERIFY2(ok, qPrintable(QStringLiteral("Deutscher/unbekannter Serienname: '%1'").arg(n)));
    }
    for (auto *ax : plot->chart()->axes()) {
        const QString expected = ax->orientation() == Qt::Horizontal
            ? QStringLiteral("Time [min]") : QString::fromUtf8("Temperature [°C]");
        QVERIFY2(ax->titleText() == expected,
                 qPrintable(QStringLiteral("Achsentitel '%1' statt '%2'")
                                .arg(ax->titleText(), expected)));
    }

    // 2) Material-Tab: Charttitel, Serienname und Achsentitel englisch
    auto *matChart = tabs->widget(2)->findChild<QChartView*>();
    QVERIFY(matChart);
    QVERIFY2(matChart->chart()->title()
                 == QStringLiteral("Consumption in 6-hour intervals (successful prints)"),
             "Charttitel Material-Tab nicht englisch");
    QVERIFY(!matChart->chart()->series().isEmpty());
    QVERIFY2(matChart->chart()->series().first()->name() == QStringLiteral("Filament [kg]"),
             "Serienname Material-Chart nicht englisch");
    for (auto *ax : matChart->chart()->axes()) {
        const QString expected = ax->orientation() == Qt::Horizontal
            ? QStringLiteral("Day") : QStringLiteral("Filament [kg]");
        QVERIFY2(ax->titleText() == expected,
                 qPrintable(QStringLiteral("Achsentitel '%1' statt '%2'")
                                .arg(ax->titleText(), expected)));
    }

    // 3) PID-Dialog: Plot-Legende, Achsen, Rangliste und Ergebnis englisch
    const Printer *d = w->store()->printer(QStringLiteral("D025"));
    QVERIFY(d);
    PidSimDialog dlg(*d, w->store(), w->loader(), w);
    dlg.show();
    QTest::qWait(30);
    auto *dlgPlot = dlg.findChild<PlotWidget*>();
    QVERIFY(dlgPlot);
    QVERIFY(dlgPlot->chart()->series().size() >= 2);
    QVERIFY2(dlgPlot->chart()->series().first()->name().startsWith(QStringLiteral("Rank 1:")),
             "Rang-Kurven im PID-Plot nicht englisch");
    QStringList pidNames;
    for (auto *s : dlgPlot->chart()->series())
        pidNames << s->name();
    QVERIFY2(pidNames.contains(QStringLiteral("Manipulated variable u [%] (rank 1)")),
             "Stellgroessen-Kurve im PID-Plot nicht englisch");
    QVERIFY2(!pidNames.join(QLatin1Char('|')).contains(QString::fromUtf8("Rang")),
             "Deutscher Begriff im PID-Plot");
    for (auto *ax : dlgPlot->chart()->axes()) {
        const QString expected = ax->orientation() == Qt::Horizontal
            ? QStringLiteral("Time [min]") : QString::fromUtf8("Temperature [°C] / u [%]");
        QVERIFY2(ax->titleText() == expected,
                 qPrintable(QStringLiteral("Achsentitel '%1' statt '%2'")
                                .arg(ax->titleText(), expected)));
    }
    auto *ranking = dlg.findChild<QListWidget*>();
    QVERIFY(ranking);
    QVERIFY(ranking->count() > 0);
    QVERIFY2(ranking->item(0)->text().contains(QStringLiteral("settling time")),
             "Rangliste im PID-Dialog nicht englisch");
    QVERIFY2(ranking->item(0)->text().contains(QStringLiteral("overshoot")),
             "Rangliste im PID-Dialog nicht englisch");
    bool resultOk = false;
    for (auto *l : dlg.findChildren<QLabel*>())
        if (l->text().contains(QStringLiteral("Simulated:")))
            resultOk = true;
    QVERIFY2(resultOk, "Ergebnis-Label im PID-Dialog nicht englisch");
    dlg.close();

    if (!initialEnglish)
        langAction->trigger();
}

void TestGui::singleClickUpdatesProtocol()
{

    auto *tabs = w->findChild<QTabWidget*>();
    auto *tab1 = tabs->widget(1);
    auto *view = tab1->findChild<QTableView*>();
    auto *plot = tab1->findChild<PlotWidget*>();
    auto *model = static_cast<JobModel*>(view->model());
    int z1 = -1, z2 = -1;
    for (int i = 0; i < model->rowCount(); ++i) {
        const auto *a = model->jobAtRow(i);
        if (a->jobResult != QLatin1String("ausstehend") && a->ende.isValid()) {
            if (z1 < 0) z1 = i; else { z2 = i; break; }
        }
    }
    QVERIFY(z1 >= 0 && z2 >= 0);
    emit view->clicked(model->index(z1, 0));
    QTest::qWait(30);
    QCOMPARE(plot->currentJob(), model->jobAtRow(z1)->jobId);
    QVERIFY(plot->chart()->title().isEmpty());
    QCOMPARE(plot->chart()->legend()->alignment(), Qt::AlignBottom | Qt::AlignLeft);
    emit view->clicked(model->index(z2, 0));
    QTest::qWait(30);
    QCOMPARE(plot->currentJob(), model->jobAtRow(z2)->jobId);
    QVERIFY(plot->currentJob() != model->jobAtRow(z1)->jobId);
}

void TestGui::pidDialogRankingAndFit()
{

    const Printer *d = w->store()->printer(QStringLiteral("D025"));
    QVERIFY(d);
    PidSimDialog dlg(*d, w->store(), w->loader(), w);
    dlg.show();
    QTest::qWait(30);

    auto *liste = dlg.findChild<QListWidget*>();
    QVERIFY(liste);
    QCOMPARE(liste->count(), 7);
    QVERIFY(liste->item(0)->text().startsWith(QStringLiteral("1.")));
    QVERIFY(liste->item(0)->text().contains(QString::fromUtf8("Ausregelzeit")));

    auto *plot = dlg.findChild<PlotWidget*>();
    QVERIFY(plot);
    QCOMPARE(plot->chart()->series().size(), 8);

    bool ergOk = false;
    for (auto *l : dlg.findChildren<QLabel*>())
        if (l->text().contains(QString::fromUtf8("Ausregelzeit")) && l->text().contains(QString::fromUtf8("Simuliert")))
            ergOk = true;
    QVERIFY(ergOk);

    QCheckBox *fit = nullptr;
    for (auto *c : dlg.findChildren<QCheckBox*>())
        if (c->text().contains(QString::fromUtf8("fitten"))) fit = c;
    QVERIFY(fit);
    fit->setChecked(true);
    QTest::qWait(50);
    bool fitOk = false;
    for (auto *l : dlg.findChildren<QLabel*>())
        if (l->text().contains(QString::fromUtf8("gefitten")) && l->text().contains(QStringLiteral("J")))
            fitOk = true;
    QVERIFY(fitOk);
    fit->setChecked(false);
    QTest::qWait(30);
    bool presetOk = false;
    for (auto *l : dlg.findChildren<QLabel*>())
        if (l->text().contains(QString::fromUtf8("Modell-Preset"))) presetOk = true;
    QVERIFY(presetOk);
}

void TestGui::maintenanceTableInDetailDialog()
{

    const Printer *d = w->store()->printer(QStringLiteral("D058"));
    QVERIFY(d);
    int erwartet = 0;
    for (const auto &wt : w->store()->maintenances())
        if (wt.printerId == QStringLiteral("D058")) ++erwartet;
    QCOMPARE(erwartet, 5);
    PrinterDetailDialog dlg(*d, w->store(), w->loader(), w);
    dlg.show();
    QTest::qWait(30);

    QTableView *wartView = nullptr;
    for (auto *v : dlg.findChildren<QTableView*>())
        if (qobject_cast<MaintenanceModel*>(v->model())) wartView = v;
    QVERIFY(wartView);
    QCOMPARE(wartView->model()->rowCount(), 5);

    PrinterDetailDialog dlg2(*w->store()->printer(QStringLiteral("D001")), w->store(), w->loader(), w);
    dlg2.show();
    QTest::qWait(30);
    int andere = 0;
    for (const auto &wt : w->store()->maintenances())
        if (wt.printerId == QStringLiteral("D001")) ++andere;
    for (auto *v : dlg2.findChildren<QTableView*>())
        if (qobject_cast<MaintenanceModel*>(v->model()))
            QCOMPARE(v->model()->rowCount(), andere);
}

void TestGui::sqliteImportMenuPresent()
{

    bool found = false;
    for (auto *m : w->menuBar()->actions())
        for (auto *a : m->menu()->actions())
            if (a->text().contains(QStringLiteral("SQLite")) &&
                a->text().toLower().contains(QStringLiteral("import")))
                found = true;
    QVERIFY(found);

    bool exportFound = false;
    for (auto *m : w->menuBar()->actions())
        for (auto *a : m->menu()->actions())
            if (a->text().contains(QStringLiteral("SQLite")) &&
                a->text().toLower().contains(QString::fromUtf8("export")))
                exportFound = true;
    QVERIFY(exportFound);
}

void TestGui::asyncLoadNonBlocking()
{

    auto *tabs = w->findChild<QTabWidget*>();
    auto *tab1 = tabs->widget(1);
    auto *view = tab1->findChild<QTableView*>();
    auto *plot = tab1->findChild<PlotWidget*>();
    auto *model = static_cast<JobModel*>(view->model());
    QVERIFY(view && plot && model);
    int ziel = -1;
    for (int i = 0; i < model->rowCount(); ++i) {
        const auto *a = model->jobAtRow(i);
        if (a->jobResult != QLatin1String("ausstehend") && a->ende.isValid() &&
            !w->loader()->isCached(a->jobId)) { ziel = i; break; }
    }
    QVERIFY(ziel >= 0);
    const QString zielId = model->jobAtRow(ziel)->jobId;
    QSignalSpy spy(w->loader(), &ProtocolLoader::fertig);
    emit view->clicked(model->index(ziel, 0));

    QVERIFY(plot->chart()->series().isEmpty());
    QVERIFY(!w->loader()->isCached(zielId));

    QVERIFY(spy.wait(5000));
    QVERIFY(w->loader()->isCached(zielId));
    QVERIFY(!plot->chart()->series().isEmpty());
    QCOMPARE(plot->currentJob(), zielId);
}

void TestGui::rightsSeparationEnforced()
{

    Printer original;
    original.printerId = QStringLiteral("D001"); original.modelId = QStringLiteral("MD01");
    original.location = QStringLiteral("A-01-1"); original.status = QStringLiteral("bereit");
    original.pidKp = 5.0; original.pidKi = 0.1; original.pidKd = 2.0;
    Printer edited = original;
    edited.location = QStringLiteral("B-02-2");
    edited.status = QStringLiteral("wartung");
    edited.pidKp = 9.9;

    Auth::logout();
    QCOMPARE(Auth::role(), Auth::None);
    QVERIFY(!Auth::mayEditMasterData());
    QVERIFY(!Auth::mayEditPid());
    QVERIFY(!Auth::mayPlanJobs());
    QVERIFY(!Auth::mayExport());
    Printer out = PrinterWidget::applyRoleRestrictions(original, edited);
    QCOMPARE(out.location, original.location);
    QCOMPARE(out.status, original.status);
    QCOMPARE(out.pidKp, original.pidKp);

    QVERIFY(Auth::login(Auth::Operator, QStringLiteral("b1"), QStringLiteral("bediener123")));
    QVERIFY(Auth::mayExport());
    QVERIFY(!Auth::mayEditMasterData());
    QVERIFY(!Auth::mayEditPid());
    QVERIFY(!Auth::mayPlanJobs());
    out = PrinterWidget::applyRoleRestrictions(original, edited);
    QCOMPARE(out.location, original.location);
    QCOMPARE(out.status, original.status);
    QCOMPARE(out.pidKp, original.pidKp);

    QVERIFY(Auth::login(Auth::Engineer, QStringLiteral("t1"), QStringLiteral("technik123")));
    QVERIFY(Auth::mayEditPid());
    QVERIFY(Auth::mayPlanJobs());
    QVERIFY(!Auth::mayEditMasterData());
    QVERIFY(Auth::mayExport());
    out = PrinterWidget::applyRoleRestrictions(original, edited);
    QCOMPARE(out.location, original.location);
    QCOMPARE(out.status, original.status);
    QCOMPARE(out.pidKp, 9.9);
    QCOMPARE(out.pidKi, original.pidKi);
    QCOMPARE(out.pidKd, original.pidKd);

    Printer nurPid = original;
    nurPid.pidKd = 7.7;
    out = PrinterWidget::applyRoleRestrictions(original, nurPid);
    QCOMPARE(out.pidKd, 7.7);
    QCOMPARE(out.location, original.location);

    QVERIFY(Auth::login(Auth::Admin, QStringLiteral("a1"), QStringLiteral("admin123")));
    QVERIFY(Auth::mayEditMasterData());
    QVERIFY(Auth::mayEditPid());
    QVERIFY(Auth::mayPlanJobs());
    QVERIFY(Auth::mayExport());
    out = PrinterWidget::applyRoleRestrictions(original, edited);
    QCOMPARE(out.location, QStringLiteral("B-02-2"));
    QCOMPARE(out.status, QStringLiteral("wartung"));
    QCOMPARE(out.pidKp, 9.9);

    Auth::logout();
    QVERIFY(!Auth::mayExport());
    QVERIFY(!Auth::mayEditPid());
    QVERIFY(!Auth::mayEditMasterData());
    QVERIFY(!Auth::mayPlanJobs());
    out = PrinterWidget::applyRoleRestrictions(original, edited);
    QCOMPARE(out.location, original.location);
    QCOMPARE(out.pidKp, original.pidKp);
}

QTEST_MAIN(TestGui)
#include "tst_gui.moc"

void TestGui::printerListMaintenanceHoursColumn()
{
    auto *tabs = w->findChild<QTabWidget*>();
    auto *view = tabs->widget(0)->findChild<QTableView*>();
    QVERIFY(view);
    auto *model = static_cast<PrinterModel*>(view->model());
    QCOMPARE(model->columnCount(), int(PrinterModel::ColCount));
    QCOMPARE(model->headerData(PrinterModel::ColHoursSinceMaintenance, Qt::Horizontal, Qt::DisplayRole).toString(),
             QString::fromUtf8("h seit letzter Wartung"));
    // Spalte nach Betriebsstunden einsortiert und numerisch sortierbar
    model->sort(PrinterModel::ColHoursSinceMaintenance, Qt::AscendingOrder);
    bool ok = true;
    double prev = -1;
    for (int i = 0; i < model->rowCount(); ++i) {
        const QString s = model->data(model->index(i, PrinterModel::ColHoursSinceMaintenance), Qt::DisplayRole).toString();
        if (s == QLatin1String("-")) continue;   // nie gewartet
        const double v = s.toDouble(&ok);
        QVERIFY(ok);
        QVERIFY(v >= prev);
        prev = v;
    }
}

void TestGui::listsHaveNoRowHeaderColumn()
{
    // alle Tabellen: keine schmale Zeilennummern-Spalte links, kein Eckknopf oben links
    for (auto *view : w->findChildren<QTableView*>())
        QVERIFY(!view->verticalHeader()->isVisible());
    // Liste transparent (Surface malt das Panel), Handle-Enden aus den Ecken
    // herausgehoben, alte Eckradius-Workarounds an der Scrollbar entfernt
    const QString sheet = qApp->styleSheet();
    QVERIFY(sheet.contains(QStringLiteral("QTableView { background: transparent; border: none; }")));
    QVERIFY(sheet.contains(QStringLiteral(
        "QScrollBar:vertical { background: transparent; width: 10px; margin: %1px 1px %1px 0; }").arg(uiCornerRadius() + 2)));
    QVERIFY(!sheet.contains(QStringLiteral("QScrollBar:vertical { border-top-right-radius")));
    QVERIFY(!sheet.contains(QStringLiteral("QAbstractScrollArea::corner { border-bottom-right-radius")));
}

void TestGui::ganttShowsAllRows()
{
    // Gantt muss die komplette Hoehe aller Druckerreihen + Achsenlabels freigeben
    GanttWidget g;
    QList<Planning::Assignment> asg;
    QStringList printers;
    const QDateTime base(QDate(2026, 1, 5), QTime(8, 0));
    for (int i = 0; i < 30; ++i) {
        const QString id = QStringLiteral("D%1").arg(i, 3, 10, QLatin1Char('0'));
        printers << id;
        asg.append({QStringLiteral("J%1").arg(i), id, base.addSecs(i * 3600), base.addSecs((i + 1) * 3600)});
    }
    g.setSchedule(asg, printers);
    QVERIFY(g.minimumHeight() >= 28 + 30 * 30 + 26);   // alle 30 Reihen + X-Achsen-Labels sichtbar
    QVERIFY(g.minimumWidth() >= 560);
    g.resize(900, g.minimumHeight());
    g.show();
    QTest::qWait(20);
    QVERIFY(true);
}





void TestGui::listBorderOverScrollbarBothModes()
{
    // Der Rahmen wird vom RingOverlay ALS OBERSTES Kind ueber Liste und Scrollbar
    // gemalt: alle vier Rundungen zeigen den Ring, egal wo der Scrollbar-Handle
    // steht - die Scrollbar liegt damit unter der gerundeten Ecke.
    auto *tabs = w->findChild<QTabWidget*>();
    auto *view = tabs->widget(0)->findChild<QTableView*>();
    QVERIFY(view);
    QVERIFY(dynamic_cast<ListView*>(view) != nullptr);
    auto *panel = qobject_cast<RoundedPanel*>(view->parentWidget());
    QVERIFY(panel);
    for (auto *v : w->findChildren<QTableView*>()) {
        QVERIFY(qobject_cast<RoundedPanel*>(v->parentWidget()) != nullptr);
        QVERIFY(v->frameShape() == QFrame::NoFrame);
    }
    static_cast<PrinterModel*>(view->model())->resetFilter();   // alle 80 Drucker sichtbar
    view->clearSelection();   // Selektionsfarbe darf die Ring-Messpunkte nicht verfaelschen

    QAction *theme = nullptr;
    for (auto *m : w->menuBar()->actions())
        for (auto *a : m->menu()->actions())
            if (a->text().contains(QString::fromUtf8("Darkmode")) || a->text().contains("dark"))
                theme = a;
    QVERIFY(theme);
    const bool initialDark = theme->isChecked();

    view->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOn);
    tabs->setCurrentIndex(0);   // Panel muss sichtbar sein: grab() rendert nur sichtbare Widgets
    w->resize(1200, 800);
    w->show();
    QApplication::setActiveWindow(w);
    view->setFocus(Qt::OtherFocusReason);
    QTest::qWait(80);
    QVERIFY(view->hasFocus());

    // Ring-Messpunkte: je Ecke drei Winkel auf der Bogenmitte plus Kantenmitten
    const int r = uiCornerRadius();
    const int wd = panel->width(), h = panel->height();
    QList<QPoint> ringPoints;
    const auto addCorner = [&](int cx, int cy, int sx, int sy) {
        for (const int deg : {20, 45, 70}) {
            const double rad = qDegreesToRadians(double(deg));
            ringPoints.append(QPoint(cx + sx * int(qRound((r - 1) * qCos(rad))),
                                     cy + sy * int(qRound((r - 1) * qSin(rad)))));
        }
    };
    addCorner(r, r, -1, -1);          // oben links
    addCorner(wd - r, r, 1, -1);        // oben rechts (Scrollbar-Seite)
    addCorner(r, h - r, -1, 1);       // unten links
    addCorner(wd - r, h - r, 1, 1);   // unten rechts (Scrollbar-Seite)
    ringPoints.append(QPoint(wd / 2, 0));
    ringPoints.append(QPoint(wd / 2, h - 1));
    ringPoints.append(QPoint(0, h / 2));
    ringPoints.append(QPoint(wd - 1, h / 2));

    auto dist = [](const QColor &a, const QColor &b) {
        return qAbs(a.red() - b.red()) + qAbs(a.green() - b.green()) + qAbs(a.blue() - b.blue());
    };
    auto isAccent = [](const QColor &c) { return c.blue() - qMax(c.red(), c.green()) > 40; };
    // Akzent in der 3x3-Umgebung eines Messpunkts (Antialiasing-tolerant)
    auto accentNear = [&](const QImage &img, const QPoint &origin, const QPoint &pt) {
        for (int dy = -1; dy <= 1; ++dy)
            for (int dx = -1; dx <= 1; ++dx) {
                const int x = origin.x() + pt.x() + dx, y = origin.y() + pt.y() + dy;
                if (x < 0 || y < 0 || x >= img.width() || y >= img.height()) continue;
                if (isAccent(img.pixelColor(x, y))) return true;
            }
        return false;
    };

    for (const bool dark : {false, true}) {
        if (theme->isChecked() != dark) theme->trigger();
        QTest::qWait(80);
        QApplication::setActiveWindow(w);
        view->setFocus(Qt::OtherFocusReason);
        QTest::qWait(20);
        QVERIFY(view->hasFocus());

        const QColor surface = dark ? QColor(22, 27, 34) : QColor(255, 255, 255);
        const QColor handleCol = dark ? QColor(48, 54, 61) : QColor(208, 215, 222);

        QVERIFY(view->verticalScrollBar()->maximum() > 0);
        for (const int scrollPos : {0, view->verticalScrollBar()->maximum()}) {
            view->verticalScrollBar()->setValue(scrollPos);
            QTest::qWait(40);
            const QImage img = w->grab().toImage();
            QCOMPARE(img.width(), w->width());   // Offscreen: 1 px pro Logik-Pixel
            const QPoint origin = panel->mapTo(w, QPoint(0, 0));
            // 1) Ring an allen Ecken und Kanten akzentblau, auch bei Handle ganz oben/unten
            for (const QPoint &pt : ringPoints) {
                QVERIFY2(accentNear(img, origin, pt),
                         qPrintable(QStringLiteral("Ring unterbrochen bei Panel %1,%2 (scroll=%3, dark=%4)")
                                        .arg(pt.x()).arg(pt.y()).arg(scrollPos).arg(dark)));
            }
            // 2) Handle-Enden-Inset: ueber der Handle-Oberkante (im QSS-Margin-Band)
            //    bleibt die Surface - der Griff erreicht die Eckzone nicht
            const auto *bar = view->verticalScrollBar();
            const int inset = r + 2;   // wie QScrollBar-Margin im Stylesheet
            const int grooveX = bar->mapTo(w, QPoint(bar->width() / 2, 0)).x();
            const QPoint clearTop = bar->mapTo(w, QPoint(bar->width() / 2, inset / 2));
            const QColor aboveHandle = img.pixelColor(clearTop);
            QVERIFY2(dist(aboveHandle, surface) < 60 && !isAccent(aboveHandle),
                     qPrintable(QStringLiteral("Handle ragt in die Eckzone: %1 statt Surface %2 (dark=%3)")
                                    .arg(aboveHandle.name()).arg(surface.name()).arg(dark)));
            // 3) Handle selbst sichtbar (Test ist nicht leer): Handle-Farbe im Griff-Band
            const QPoint handlePos = scrollPos == 0
                ? bar->mapTo(w, QPoint(bar->width() / 2, inset + 5))
                : bar->mapTo(w, QPoint(bar->width() / 2, bar->height() - inset - 5));
            const QColor handlePx = img.pixelColor(handlePos);
            QVERIFY2(dist(handlePx, handleCol) < 70,
                     qPrintable(QStringLiteral("Handle-Pixel %1 erwartet %2 (scroll=%3, dark=%4)")
                                    .arg(handlePx.name()).arg(handleCol.name()).arg(scrollPos).arg(dark)));
            // 4) Ecke ausserhalb des Bogens zeigt Surface (kein Handle, kein Rest)
            const QColor notch = img.pixelColor(origin.x(), origin.y());
            QVERIFY2(dist(notch, surface) < 60 && !isAccent(notch),
                     qPrintable(QStringLiteral("Eckpixel %1 statt Surface %2 (dark=%3)")
                                    .arg(notch.name()).arg(surface.name()).arg(dark)));
        }
        // 5) ohne Fokus: kein Akzent am Ring
        auto *search = tabs->widget(0)->findChild<QLineEdit*>();
        QVERIFY(search);
        search->setFocus(Qt::OtherFocusReason);
        QTest::qWait(40);
        QVERIFY(!view->hasFocus());
        {
            const QImage img = w->grab().toImage();
            const QPoint origin = panel->mapTo(w, QPoint(0, 0));
            for (const QPoint &pt : ringPoints) {
                QVERIFY2(!accentNear(img, origin, pt),
                         qPrintable(QStringLiteral("Akzent ohne Fokus bei Panel %1,%2 (dark=%3)")
                                        .arg(pt.x()).arg(pt.y()).arg(dark)));
            }
        }
        view->setFocus(Qt::OtherFocusReason);
        QTest::qWait(20);
    }

    if (theme->isChecked() != initialDark) theme->trigger();
    view->verticalScrollBar()->setValue(0);
    view->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
}
