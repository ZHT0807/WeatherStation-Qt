#pragma once

#include "DataManager.h"
#include "SensorSimulator.h"
#include "WeatherData.h"

#include <QMainWindow>
#include <QVector>

class QChartView;
class QComboBox;
class QDateEdit;
class QLabel;
class QPushButton;
class QSpinBox;
class QTableWidget;
class QTimer;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

private:
    enum QueryMode {
        ShowAll,
        ByLocation,
        ByDate,
        ByDateRange,
        ByLocationAndDateRange
    };

    DataManager dataManager_;
    SensorSimulator sensor_;
    QVector<WeatherData> displayedData_;

    QTimer *collectionTimer_ = nullptr;
    QLabel *statusLabel_ = nullptr;
    QLabel *messageLabel_ = nullptr;
    QSpinBox *intervalSpinBox_ = nullptr;
    QPushButton *startButton_ = nullptr;
    QPushButton *stopButton_ = nullptr;
    QPushButton *collectOnceButton_ = nullptr;
    QPushButton *saveButton_ = nullptr;
    QPushButton *clearButton_ = nullptr;
    QComboBox *queryModeComboBox_ = nullptr;
    QComboBox *locationComboBox_ = nullptr;
    QDateEdit *dateEdit_ = nullptr;
    QDateEdit *startDateEdit_ = nullptr;
    QDateEdit *endDateEdit_ = nullptr;
    QPushButton *queryButton_ = nullptr;
    QPushButton *resetQueryButton_ = nullptr;
    QTableWidget *table_ = nullptr;
    QChartView *chartView_ = nullptr;
    QComboBox *dataTypeComboBox_ = nullptr;
    QComboBox *chartTypeComboBox_ = nullptr;

    void buildUi();
    void connectSignals();
    void applyStyle();
    void refreshAll();
    void refreshLocationChoices();
    void refreshTable(const QVector<WeatherData> &data);
    void refreshChart(const QVector<WeatherData> &data);
    void updateStatus();
    void updateQueryControls();
    void showMessage(const QString &message, bool error = false);
    void startCollection();
    void stopCollection();
    void collectOnce();
    void applyQuery();
    void resetQuery();
    void saveData();
    void clearData();
    DataType selectedDataType() const;
    ChartType selectedChartType() const;
    QueryMode selectedQueryMode() const;
    QVector<WeatherData> queryData() const;
};
