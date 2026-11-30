// Qt-Tabellenmodelle fuer Drucker, Auftraege, Materialien, Wartungen, Log.
#pragma once

#include "datatypes.h"
#include "datastore.h"
#include <QAbstractTableModel>
#include <QStyledItemDelegate>
#include <QTableView>
#include <QWidget>

class PrinterModel : public QAbstractTableModel {
    Q_OBJECT
public:
    enum { ColId = 0, ColModel, ColLocation, ColOperatingHours, ColHoursSinceMaintenance, ColStatus, ColCount };
    explicit PrinterModel(const DataStore *store, QObject *parent = nullptr);
    int rowCount(const QModelIndex &p = {}) const override;
    int columnCount(const QModelIndex &p = {}) const override;
    QVariant data(const QModelIndex &i, int role) const override;
    QVariant headerData(int s, Qt::Orientation o, int role) const override;
    void sort(int column, Qt::SortOrder order) override;
    const Printer *printerAtRow(int row) const;
    void setFilter(const QString &text, const QString &statusFilter, const QString &kinematicsFilter);
    void resetFilter();
    void retranslate() { emit headerDataChanged(Qt::Horizontal, 0, ColCount - 1); }
    void refresh() { rebuild(); }
private:
    void rebuild();
    const DataStore *m_store;
    QList<const Printer*> m_rows;
    QString m_filterText, m_status, m_kinematics;
};

class JobModel : public QAbstractTableModel {
    Q_OBJECT
public:
    enum { ColId = 0, ColPrinter, ColPart, ColStart, ColDuration, ColResult, ColError, ColCount };
    explicit JobModel(const DataStore *store, QObject *parent = nullptr);
    int rowCount(const QModelIndex &p = {}) const override;
    int columnCount(const QModelIndex &p = {}) const override;
    QVariant data(const QModelIndex &i, int role) const override;
    QVariant headerData(int s, Qt::Orientation o, int role) const override;
    void sort(int column, Qt::SortOrder order) override;
    const Job *jobAtRow(int row) const;
    void setFilter(const QString &text, const QString &resultFilter);
    void setPrinterOnly(const QString &printerId);
    void resetFilter();
    void retranslate() { emit headerDataChanged(Qt::Horizontal, 0, ColCount - 1); }
    void refresh() { rebuild(); }
private:
    void rebuild();
    const DataStore *m_store;
    QList<const Job*> m_rows;
    QString m_filterText, m_resultLabel, m_printerId;
};

class MaterialModel : public QAbstractTableModel {
    Q_OBJECT
public:
    enum { ColId = 0, ColBez, ColNozzle, ColBed, ColDensity, ColPrice, ColFan, ColWeeklyConsumption, ColCount };
    explicit MaterialModel(const DataStore *store, QObject *parent = nullptr);
    int rowCount(const QModelIndex &p = {}) const override;
    int columnCount(const QModelIndex &p = {}) const override;
    QVariant data(const QModelIndex &i, int role) const override;
    QVariant headerData(int s, Qt::Orientation o, int role) const override;
    void sort(int column, Qt::SortOrder order) override;
    void retranslate() { emit headerDataChanged(Qt::Horizontal, 0, ColCount - 1); }
public slots:
    void refresh() { rebuild(); }
private:
    void rebuild();
    const DataStore *m_store;
    QList<const Material*> m_rows;
};

class MaintenanceModel : public QAbstractTableModel {
    Q_OBJECT
public:
    enum { ColId = 0, ColPrinter, ColDate, ColArt, ColDuration, ColNote, ColCount };
    explicit MaintenanceModel(const DataStore *store, QObject *parent = nullptr);
    int rowCount(const QModelIndex &p = {}) const override;
    int columnCount(const QModelIndex &p = {}) const override;
    QVariant data(const QModelIndex &i, int role) const override;
    QVariant headerData(int s, Qt::Orientation o, int role) const override;
    void setPrinterOnly(const QString &printerId);
    void retranslate() { emit headerDataChanged(Qt::Horizontal, 0, ColCount - 1); }
    void refresh() { rebuild(); }
private:
    void rebuild();
    const DataStore *m_store;
    QList<const Maintenance*> m_rows;
    QString m_printerId;
};

class LogModel : public QAbstractTableModel {
    Q_OBJECT
public:
    enum { ColTime = 0, ColCategory, ColJob, ColMessage, ColCount };
    explicit LogModel(const DataStore *store, QObject *parent = nullptr);
    int rowCount(const QModelIndex &p = {}) const override;
    int columnCount(const QModelIndex &p = {}) const override;
    QVariant data(const QModelIndex &i, int role) const override;
    QVariant headerData(int s, Qt::Orientation o, int role) const override;
    void setCategoryFilter(int category);
    void retranslate() { emit headerDataChanged(Qt::Horizontal, 0, ColCount - 1); }
    void refresh();
private:
    void rebuildIndex();
    const DataStore *m_store;
    QList<int> m_index;
    int m_categoryFilter = -1;
};

// Anzeige-Uebersetzung fuer Datenwerte (Status/Ergebnis) an einer gemeinsamen
// Stelle: unbekannte Werte bleiben Rohdaten. Wird von Modellen, Filtern und
// Bearbeiten-Dialog gemeinsam genutzt, damit alle dieselbe Sprache zeigen.
QString statusDisplay(const QString &s);
QString resultDisplay(const QString &s);

// Delegate ohne Fokus-Rechteck: Qt zeichnet den Fokusrahmen (State_HasFocus)
// direkt im Style - per Stylesheet allein nicht zuverlaessig entfernbar.
// Diese Delegate zeichnet ihn nicht, die Selektion bleibt voll sichtbar.
class NoFocusDelegate : public QStyledItemDelegate {
    Q_OBJECT
public:
    using QStyledItemDelegate::QStyledItemDelegate;
    void paint(QPainter *p, const QStyleOptionViewItem &opt, const QModelIndex &idx) const override;
};

// Rahmen-Overlay: Qt malt Eltern-Widgets immer UNTER ihren Kindern, ein Rahmen
// im paintEvent des Panels laege also unter Liste und Scrollbar und waere in den
// Ecken unterbrochen. Das Overlay ist dagegen das oberste Kind des Panels und
// malt den Ring ueber allem - die Scrollbar liegt damit unter der gerundeten
// Ecke. Es ist fuer Maus-Ereignisse transparent, Klicks erreichen die Liste.
class RoundedPanel;
class ListView;

class RingOverlay : public QWidget {
    Q_OBJECT
public:
    explicit RingOverlay(RoundedPanel *panel);
protected:
    void paintEvent(QPaintEvent *e) override;
    bool event(QEvent *e) override;
private:
    RoundedPanel *m_panel;
};

// Karte mit abgerundeten Ecken um eine Liste: malt die Surface-Fuellung UNTER
// der Liste (borderlos und transparent, damit die Fuellung durchscheint), das
// RingOverlay malt den Rahmen DARUEBER. Fokus der Liste faerbt den Ring um.
class RoundedPanel : public QWidget {
    Q_OBJECT
public:
    explicit RoundedPanel(QWidget *parent = nullptr);
    QColor ringColor() const;
    bool hasFocusedView() const;
    ListView *createView();   // List-Child anlegen (Layout mit 1-px-Rand inklusive)
protected:
    void paintEvent(QPaintEvent *e) override;
    void resizeEvent(QResizeEvent *e) override;
    bool event(QEvent *e) override;
private:
    RingOverlay *m_ring = nullptr;
};

// QTableView mit den gemeinsamen Listen-Defaults dieser App: kein eigener
// Rahmen (malt das Panel), keine Zeilenkopf-Spalte, kein Fokus-Rechteck in
// Zellen, nicht editierbar, wechselnde Zeilenfarben, gestreckte Spalten,
// ganze Zeilen selektierbar. Sortierung/Kontextmenue setzt der Aufrufer.
class ListView : public QTableView {
    Q_OBJECT
public:
    explicit ListView(QWidget *parent = nullptr);
protected:
    void focusInEvent(QFocusEvent *e) override;
    void focusOutEvent(QFocusEvent *e) override;
};

