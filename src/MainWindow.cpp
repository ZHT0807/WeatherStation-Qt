#include "MainWindow.h"

#include <QtCharts/QBarCategoryAxis>
#include <QtCharts/QBarSeries>
#include <QtCharts/QBarSet>
#include <QtCharts/QChart>
#include <QtCharts/QChartView>
#include <QtCharts/QDateTimeAxis>
#include <QtCharts/QLineSeries>
#include <QtCharts/QValueAxis>

#include <QApplication>
#include <QBrush>
#include <QColor>
#include <QComboBox>
#include <QDateEdit>
#include <QGridLayout>
#include <QGroupBox>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QPainter>
#include <QPen>
#include <QPushButton>
#include <QSet>
#include <QSpinBox>
#include <QSplitter>
#include <QTableWidget>
#include <QTimer>
#include <QVBoxLayout>

#include <algorithm>

namespace {
QTableWidgetItem *readOnlyItem(const QString &text)
{
    auto *item = new QTableWidgetItem(text);
    item->setFlags(item->flags() & ~Qt::ItemIsEditable);
    return item;
}

QString valueLabel(double value, const QString &unit)
{
    if (unit.isEmpty()) {
        return QString::number(value, 'f', 1);
    }
    return QStringLiteral("%1 %2").arg(QString::number(value, 'f', 1), unit);
}
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    buildUi();
    connectSignals();
    applyStyle();
    refreshLocationChoices();
    resetQuery();
}

void MainWindow::buildUi()
{
    setWindowTitle(QStringLiteral("微型气象站数据系统"));
    resize(1180, 780);

    collectionTimer_ = new QTimer(this);

    auto *central = new QWidget(this);
    auto *mainLayout = new QVBoxLayout(central);
    mainLayout->setContentsMargins(14, 14, 14, 14);
    mainLayout->setSpacing(10);

    auto *controlGroup = new QGroupBox(QStringLiteral("采集控制"), central);
    auto *controlLayout = new QHBoxLayout(controlGroup);
    statusLabel_ = new QLabel(controlGroup);
    intervalSpinBox_ = new QSpinBox(controlGroup);
    intervalSpinBox_->setRange(1, 3600);
    intervalSpinBox_->setValue(5);
    intervalSpinBox_->setSuffix(QStringLiteral(" 秒"));
    intervalSpinBox_->setFixedWidth(100);

    startButton_ = new QPushButton(QStringLiteral("开始采集"), controlGroup);
    stopButton_ = new QPushButton(QStringLiteral("停止采集"), controlGroup);
    collectOnceButton_ = new QPushButton(QStringLiteral("采集一次"), controlGroup);
    saveButton_ = new QPushButton(QStringLiteral("保存数据"), controlGroup);
    clearButton_ = new QPushButton(QStringLiteral("清空数据"), controlGroup);

    controlLayout->addWidget(statusLabel_, 1);
    controlLayout->addWidget(new QLabel(QStringLiteral("采集间隔:"), controlGroup));
    controlLayout->addWidget(intervalSpinBox_);
    controlLayout->addWidget(startButton_);
    controlLayout->addWidget(stopButton_);
    controlLayout->addWidget(collectOnceButton_);
    controlLayout->addWidget(saveButton_);
    controlLayout->addWidget(clearButton_);
    mainLayout->addWidget(controlGroup);

    auto *queryGroup = new QGroupBox(QStringLiteral("查询条件"), central);
    auto *queryLayout = new QGridLayout(queryGroup);
    queryModeComboBox_ = new QComboBox(queryGroup);
    queryModeComboBox_->addItem(QStringLiteral("显示全部数据"), ShowAll);
    queryModeComboBox_->addItem(QStringLiteral("按地点查询"), ByLocation);
    queryModeComboBox_->addItem(QStringLiteral("按日期查询"), ByDate);
    queryModeComboBox_->addItem(QStringLiteral("按日期范围查询"), ByDateRange);
    queryModeComboBox_->addItem(QStringLiteral("按地点 + 日期范围查询"), ByLocationAndDateRange);

    locationComboBox_ = new QComboBox(queryGroup);
    locationComboBox_->setEditable(true);
    locationComboBox_->setMinimumWidth(140);

    dateEdit_ = new QDateEdit(QDate::currentDate(), queryGroup);
    startDateEdit_ = new QDateEdit(QDate::currentDate(), queryGroup);
    endDateEdit_ = new QDateEdit(QDate::currentDate(), queryGroup);
    for (QDateEdit *edit : {dateEdit_, startDateEdit_, endDateEdit_}) {
        edit->setDisplayFormat(QStringLiteral("yyyy-MM-dd"));
        edit->setCalendarPopup(true);
    }

    queryButton_ = new QPushButton(QStringLiteral("查询"), queryGroup);
    resetQueryButton_ = new QPushButton(QStringLiteral("重置"), queryGroup);

    queryLayout->addWidget(new QLabel(QStringLiteral("查询方式:"), queryGroup), 0, 0);
    queryLayout->addWidget(queryModeComboBox_, 0, 1);
    queryLayout->addWidget(new QLabel(QStringLiteral("地点:"), queryGroup), 0, 2);
    queryLayout->addWidget(locationComboBox_, 0, 3);
    queryLayout->addWidget(new QLabel(QStringLiteral("日期:"), queryGroup), 0, 4);
    queryLayout->addWidget(dateEdit_, 0, 5);
    queryLayout->addWidget(new QLabel(QStringLiteral("起始日期:"), queryGroup), 1, 0);
    queryLayout->addWidget(startDateEdit_, 1, 1);
    queryLayout->addWidget(new QLabel(QStringLiteral("结束日期:"), queryGroup), 1, 2);
    queryLayout->addWidget(endDateEdit_, 1, 3);
    queryLayout->addWidget(queryButton_, 1, 4);
    queryLayout->addWidget(resetQueryButton_, 1, 5);
    mainLayout->addWidget(queryGroup);

    auto *splitter = new QSplitter(Qt::Vertical, central);

    auto *tableGroup = new QGroupBox(QStringLiteral("天气数据"), splitter);
    auto *tableLayout = new QVBoxLayout(tableGroup);
    table_ = new QTableWidget(tableGroup);
    table_->setColumnCount(15);
    table_->setHorizontalHeaderLabels({
        QStringLiteral("日期"), QStringLiteral("时间"), QStringLiteral("地点"),
        QStringLiteral("天气"), QStringLiteral("温度(℃)"), QStringLiteral("湿度(%)"),
        QStringLiteral("气压(hPa)"), QStringLiteral("风向"), QStringLiteral("风速(m/s)"),
        QStringLiteral("降水(mm)"), QStringLiteral("紫外线"), QStringLiteral("能见度(km)"),
        QStringLiteral("AQI"), QStringLiteral("露点(℃)"), QStringLiteral("云量(%)")
    });
    table_->setAlternatingRowColors(true);
    table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    table_->setSelectionMode(QAbstractItemView::SingleSelection);
    table_->verticalHeader()->setVisible(false);
    table_->horizontalHeader()->setStretchLastSection(true);
    table_->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    table_->setSortingEnabled(true);
    tableLayout->addWidget(table_);
    splitter->addWidget(tableGroup);

    auto *chartGroup = new QGroupBox(QStringLiteral("数据图表"), splitter);
    auto *chartLayout = new QVBoxLayout(chartGroup);
    auto *chartControls = new QHBoxLayout();
    dataTypeComboBox_ = new QComboBox(chartGroup);
    dataTypeComboBox_->addItem(QStringLiteral("温度"), static_cast<int>(DataType::Temperature));
    dataTypeComboBox_->addItem(QStringLiteral("湿度"), static_cast<int>(DataType::Humidity));
    dataTypeComboBox_->addItem(QStringLiteral("气压"), static_cast<int>(DataType::Pressure));
    dataTypeComboBox_->addItem(QStringLiteral("紫外线指数"), static_cast<int>(DataType::UvIndex));
    dataTypeComboBox_->addItem(QStringLiteral("能见度"), static_cast<int>(DataType::Visibility));
    dataTypeComboBox_->addItem(QStringLiteral("空气质量"), static_cast<int>(DataType::AirQuality));
    dataTypeComboBox_->addItem(QStringLiteral("露点温度"), static_cast<int>(DataType::DewPoint));
    dataTypeComboBox_->addItem(QStringLiteral("云量"), static_cast<int>(DataType::CloudCover));

    chartTypeComboBox_ = new QComboBox(chartGroup);
    chartTypeComboBox_->addItem(QStringLiteral("折线图"), static_cast<int>(ChartType::Line));
    chartTypeComboBox_->addItem(QStringLiteral("柱状图"), static_cast<int>(ChartType::Bar));

    chartControls->addWidget(new QLabel(QStringLiteral("指标:"), chartGroup));
    chartControls->addWidget(dataTypeComboBox_);
    chartControls->addWidget(new QLabel(QStringLiteral("图表类型:"), chartGroup));
    chartControls->addWidget(chartTypeComboBox_);
    chartControls->addStretch();
    chartLayout->addLayout(chartControls);

    chartView_ = new QChartView(new QChart(), chartGroup);
    chartView_->setRenderHint(QPainter::Antialiasing);
    chartView_->setMinimumHeight(260);
    chartLayout->addWidget(chartView_);
    splitter->addWidget(chartGroup);
    splitter->setStretchFactor(0, 3);
    splitter->setStretchFactor(1, 2);
    mainLayout->addWidget(splitter, 1);

    messageLabel_ = new QLabel(central);
    messageLabel_->setMinimumHeight(24);
    mainLayout->addWidget(messageLabel_);

    setCentralWidget(central);
}

void MainWindow::connectSignals()
{
    connect(collectionTimer_, &QTimer::timeout, this, &MainWindow::collectOnce);
    connect(startButton_, &QPushButton::clicked, this, &MainWindow::startCollection);
    connect(stopButton_, &QPushButton::clicked, this, &MainWindow::stopCollection);
    connect(collectOnceButton_, &QPushButton::clicked, this, &MainWindow::collectOnce);
    connect(saveButton_, &QPushButton::clicked, this, &MainWindow::saveData);
    connect(clearButton_, &QPushButton::clicked, this, &MainWindow::clearData);
    connect(queryButton_, &QPushButton::clicked, this, &MainWindow::applyQuery);
    connect(resetQueryButton_, &QPushButton::clicked, this, &MainWindow::resetQuery);
    connect(queryModeComboBox_, &QComboBox::currentIndexChanged, this, &MainWindow::updateQueryControls);
    connect(dataTypeComboBox_, &QComboBox::currentIndexChanged, this, [this] {
        refreshChart(displayedData_);
        updateStatus();
    });
    connect(chartTypeComboBox_, &QComboBox::currentIndexChanged, this, [this] {
        refreshChart(displayedData_);
    });
    connect(intervalSpinBox_, &QSpinBox::valueChanged, this, [this](int seconds) {
        if (collectionTimer_->isActive()) {
            collectionTimer_->start(seconds * 1000);
        }
        updateStatus();
    });
}

void MainWindow::applyStyle()
{
    qApp->setFont(QFont(QStringLiteral("Microsoft YaHei"), 10));
    setStyleSheet(QStringLiteral(
        "QWidget { color: #111827; }"
        "QMainWindow { background: #eef3f8; }"
        "QGroupBox { border: 1px solid #9aa8ba; border-radius: 6px; margin-top: 10px; padding: 10px; background: #ffffff; color: #111827; }"
        "QGroupBox::title { subcontrol-origin: margin; left: 10px; padding: 0 5px; color: #111827; font-weight: 700; }"
        "QLabel { color: #111827; }"
        "QPushButton { color: #111827; font-weight: 600; padding: 6px 12px; border: 1px solid #7f8ea3; border-radius: 5px; background: #e6edf5; }"
        "QPushButton:hover { background: #d6e3f1; border-color: #53657d; }"
        "QPushButton:pressed { background: #c8d8ea; }"
        "QPushButton:disabled { color: #4b5563; background: #e5e7eb; border-color: #cbd5e1; }"
        "QComboBox, QDateEdit, QSpinBox, QLineEdit { color: #111827; background: #ffffff; border: 1px solid #7f8ea3; border-radius: 4px; padding: 4px 6px; selection-background-color: #bfdbfe; selection-color: #111827; }"
        "QComboBox:disabled, QDateEdit:disabled, QSpinBox:disabled, QLineEdit:disabled { color: #374151; background: #f3f4f6; border-color: #cbd5e1; }"
        "QComboBox QAbstractItemView { color: #111827; background: #ffffff; selection-background-color: #dbeafe; selection-color: #111827; }"
        "QTableWidget { color: #111827; background: #ffffff; alternate-background-color: #f8fafc; gridline-color: #cbd5e1; selection-background-color: #bfdbfe; selection-color: #111827; }"
        "QTableWidget::item { color: #111827; padding: 3px; }"
        "QHeaderView::section { color: #111827; font-weight: 700; background: #dfe8f2; padding: 5px; border: 0; border-right: 1px solid #b7c4d3; border-bottom: 1px solid #b7c4d3; }"
        "QToolTip { color: #111827; background: #ffffff; border: 1px solid #7f8ea3; }"
    ));
}

void MainWindow::refreshAll()
{
    displayedData_ = queryData();
    refreshLocationChoices();
    refreshTable(displayedData_);
    refreshChart(displayedData_);
    updateStatus();
}

void MainWindow::refreshLocationChoices()
{
    const QString previousText = locationComboBox_->currentText();
    QStringList values;
    QSet<QString> seen;
    auto appendUnique = [&values, &seen](const QString &value) {
        const QString trimmed = value.trimmed();
        if (!trimmed.isEmpty() && !seen.contains(trimmed)) {
            seen.insert(trimmed);
            values.push_back(trimmed);
        }
    };

    for (const QString &location : sensor_.locations()) {
        appendUnique(location);
    }
    for (const WeatherData &data : dataManager_.allData()) {
        appendUnique(data.location);
    }

    locationComboBox_->blockSignals(true);
    locationComboBox_->clear();
    locationComboBox_->addItems(values);
    if (!previousText.isEmpty()) {
        locationComboBox_->setEditText(previousText);
    }
    locationComboBox_->blockSignals(false);
}

void MainWindow::refreshTable(const QVector<WeatherData> &data)
{
    table_->setSortingEnabled(false);
    table_->setRowCount(data.size());

    for (int row = 0; row < data.size(); ++row) {
        const WeatherData &item = data.at(row);
        const QStringList values = {
            item.date,
            item.time,
            item.location,
            item.weatherConditionText(),
            QString::number(item.temperature, 'f', 1),
            QString::number(item.humidity, 'f', 1),
            QString::number(item.pressure, 'f', 1),
            item.windDirectionText(),
            QString::number(item.windSpeed, 'f', 1),
            QString::number(item.precipitation, 'f', 1),
            QString::number(item.uvIndex),
            QString::number(item.visibility, 'f', 1),
            QString::number(item.airQuality),
            QString::number(item.dewPoint, 'f', 1),
            QString::number(item.cloudCover, 'f', 1)
        };

        for (int col = 0; col < values.size(); ++col) {
            table_->setItem(row, col, readOnlyItem(values.at(col)));
        }
    }

    table_->resizeColumnsToContents();
    table_->setSortingEnabled(true);
}

void MainWindow::refreshChart(const QVector<WeatherData> &data)
{
    const DataType dataType = selectedDataType();
    const QString metric = WeatherData::dataTypeText(dataType);
    const QString unit = WeatherData::dataTypeUnit(dataType);
    const int count = qMin(data.size(), selectedChartType() == ChartType::Line ? 15 : 12);
    const QVector<WeatherData> chartData = data.mid(qMax(0, data.size() - count));

    auto *chart = new QChart();
    chart->setTitle(chartData.isEmpty()
                        ? QStringLiteral("暂无可显示的数据")
                        : QStringLiteral("%1趋势 - 最近%2条记录").arg(metric).arg(chartData.size()));
    chart->setAnimationOptions(QChart::SeriesAnimations);
    chart->setBackgroundBrush(QBrush(QColor(QStringLiteral("#ffffff"))));
    chart->setPlotAreaBackgroundBrush(QBrush(QColor(QStringLiteral("#f8fafc"))));
    chart->setPlotAreaBackgroundVisible(true);
    chart->setTitleBrush(QBrush(QColor(QStringLiteral("#111827"))));
    chart->setTitleFont(QFont(QStringLiteral("Microsoft YaHei"), 11, QFont::DemiBold));
    chart->legend()->setVisible(false);

    auto styleAxis = [](QAbstractAxis *axis) {
        axis->setLabelsBrush(QBrush(QColor(QStringLiteral("#111827"))));
        axis->setTitleBrush(QBrush(QColor(QStringLiteral("#111827"))));
        axis->setLinePen(QPen(QColor(QStringLiteral("#374151"))));
        axis->setGridLinePen(QPen(QColor(QStringLiteral("#cbd5e1"))));
        axis->setLabelsFont(QFont(QStringLiteral("Microsoft YaHei"), 9));
        axis->setTitleFont(QFont(QStringLiteral("Microsoft YaHei"), 9, QFont::DemiBold));
    };

    if (chartData.isEmpty()) {
        QChart *oldChart = chartView_->chart();
        chartView_->setChart(chart);
        if (oldChart) oldChart->deleteLater();
        return;
    }

    double minValue = chartData.first().valueFor(dataType);
    double maxValue = minValue;
    for (const WeatherData &item : chartData) {
        const double value = item.valueFor(dataType);
        minValue = qMin(minValue, value);
        maxValue = qMax(maxValue, value);
    }
    if (qFuzzyCompare(minValue, maxValue)) {
        minValue -= 1.0;
        maxValue += 1.0;
    } else {
        const double padding = (maxValue - minValue) * 0.12;
        minValue -= padding;
        maxValue += padding;
    }

    if (selectedChartType() == ChartType::Line) {
        auto *series = new QLineSeries();
        series->setName(metric);
        series->setPointsVisible(true);
        series->setColor(QColor(QStringLiteral("#0f766e")));

        qint64 minTime = chartData.first().timestamp.toMSecsSinceEpoch();
        qint64 maxTime = minTime;
        for (const WeatherData &item : chartData) {
            const qint64 x = item.timestamp.toMSecsSinceEpoch();
            series->append(x, item.valueFor(dataType));
            minTime = qMin(minTime, x);
            maxTime = qMax(maxTime, x);
        }

        chart->addSeries(series);

        if (minTime == maxTime) {
            minTime -= 60000;
            maxTime += 60000;
        }

        auto *axisX = new QDateTimeAxis();
        axisX->setFormat(QStringLiteral("MM-dd HH:mm"));
        axisX->setTitleText(QStringLiteral("时间"));
        axisX->setTickCount(qBound(2, chartData.size(), 6));
        axisX->setRange(QDateTime::fromMSecsSinceEpoch(minTime),
                        QDateTime::fromMSecsSinceEpoch(maxTime));
        styleAxis(axisX);

        auto *axisY = new QValueAxis();
        axisY->setTitleText(unit.isEmpty() ? metric : QStringLiteral("%1(%2)").arg(metric, unit));
        axisY->setLabelFormat(QStringLiteral("%.1f"));
        axisY->setRange(minValue, maxValue);
        styleAxis(axisY);

        chart->addAxis(axisX, Qt::AlignBottom);
        chart->addAxis(axisY, Qt::AlignLeft);
        series->attachAxis(axisX);
        series->attachAxis(axisY);
    } else {
        auto *set = new QBarSet(metric);
        set->setColor(QColor(QStringLiteral("#2563eb")));
        set->setBorderColor(QColor(QStringLiteral("#1e3a8a")));
        QStringList categories;
        for (const WeatherData &item : chartData) {
            set->append(item.valueFor(dataType));
            categories.push_back(QStringLiteral("%1\n%2").arg(item.location, item.time.left(5)));
        }

        auto *series = new QBarSeries();
        series->append(set);
        chart->addSeries(series);

        auto *axisX = new QBarCategoryAxis();
        axisX->append(categories);
        styleAxis(axisX);

        auto *axisY = new QValueAxis();
        axisY->setTitleText(unit.isEmpty() ? metric : QStringLiteral("%1(%2)").arg(metric, unit));
        axisY->setLabelFormat(QStringLiteral("%.1f"));
        axisY->setRange(qMin(0.0, minValue), maxValue);
        styleAxis(axisY);

        chart->addAxis(axisX, Qt::AlignBottom);
        chart->addAxis(axisY, Qt::AlignLeft);
        series->attachAxis(axisX);
        series->attachAxis(axisY);
    }

    QChart *oldChart = chartView_->chart();
    chartView_->setChart(chart);
    if (oldChart) oldChart->deleteLater();
}

void MainWindow::updateStatus()
{
    statusLabel_->setText(QStringLiteral("状态: %1 | 间隔: %2秒 | 数据量: %3 | 当前指标: %4")
                              .arg(collectionTimer_->isActive() ? QStringLiteral("采集中") : QStringLiteral("已停止"))
                              .arg(intervalSpinBox_->value())
                              .arg(dataManager_.allData().size())
                              .arg(WeatherData::dataTypeText(selectedDataType())));
}

void MainWindow::updateQueryControls()
{
    const QueryMode mode = selectedQueryMode();
    locationComboBox_->setEnabled(mode == ByLocation || mode == ByLocationAndDateRange);
    dateEdit_->setEnabled(mode == ByDate);
    startDateEdit_->setEnabled(mode == ByDateRange || mode == ByLocationAndDateRange);
    endDateEdit_->setEnabled(mode == ByDateRange || mode == ByLocationAndDateRange);
}

void MainWindow::showMessage(const QString &message, bool error)
{
    messageLabel_->setText(message);
    messageLabel_->setStyleSheet(error
                                     ? QStringLiteral("color: #b42318; font-weight: 600;")
                                     : QStringLiteral("color: #0f766e; font-weight: 600;"));
}

void MainWindow::startCollection()
{
    collectionTimer_->start(intervalSpinBox_->value() * 1000);
    showMessage(QStringLiteral("已开始自动采集数据"));
    updateStatus();
}

void MainWindow::stopCollection()
{
    collectionTimer_->stop();
    showMessage(QStringLiteral("已停止自动采集数据"));
    updateStatus();
}

void MainWindow::collectOnce()
{
    const WeatherData data = sensor_.collectData();
    if (!dataManager_.addData(data)) {
        showMessage(QStringLiteral("采集到无效数据或保存失败"), true);
        refreshAll();
        return;
    }

    refreshAll();
    showMessage(QStringLiteral("已采集: %1 %2 %3")
                    .arg(data.location, data.weatherConditionText(),
                         valueLabel(data.temperature, QStringLiteral("℃"))));
}

void MainWindow::applyQuery()
{
    if ((selectedQueryMode() == ByDateRange || selectedQueryMode() == ByLocationAndDateRange) &&
        startDateEdit_->date() > endDateEdit_->date()) {
        showMessage(QStringLiteral("起始日期不能晚于结束日期"), true);
        return;
    }

    refreshAll();
    showMessage(QStringLiteral("查询完成，共 %1 条记录").arg(displayedData_.size()),
                displayedData_.isEmpty());
}

void MainWindow::resetQuery()
{
    queryModeComboBox_->setCurrentIndex(0);
    dateEdit_->setDate(QDate::currentDate());
    startDateEdit_->setDate(QDate::currentDate());
    endDateEdit_->setDate(QDate::currentDate());
    refreshAll();
    updateQueryControls();
    showMessage(QStringLiteral("已显示全部数据"));
}

void MainWindow::saveData()
{
    const bool ok = dataManager_.saveToFile();
    showMessage(ok
                    ? QStringLiteral("数据已保存到 %1").arg(dataManager_.dataFilePath())
                    : QStringLiteral("数据保存失败"),
                !ok);
}

void MainWindow::clearData()
{
    const auto result = QMessageBox::question(
        this,
        QStringLiteral("确认清空"),
        QStringLiteral("确定要清空所有天气数据吗？此操作会同时更新 weather_data.txt。"));

    if (result != QMessageBox::Yes) {
        return;
    }

    const bool ok = dataManager_.clearData();
    refreshAll();
    showMessage(ok ? QStringLiteral("数据已清空") : QStringLiteral("数据已清空，但保存失败"), !ok);
}

DataType MainWindow::selectedDataType() const
{
    return static_cast<DataType>(dataTypeComboBox_->currentData().toInt());
}

ChartType MainWindow::selectedChartType() const
{
    return static_cast<ChartType>(chartTypeComboBox_->currentData().toInt());
}

MainWindow::QueryMode MainWindow::selectedQueryMode() const
{
    return static_cast<QueryMode>(queryModeComboBox_->currentData().toInt());
}

QVector<WeatherData> MainWindow::queryData() const
{
    switch (selectedQueryMode()) {
    case ShowAll:
        return dataManager_.allData();
    case ByLocation:
        return dataManager_.dataByLocation(locationComboBox_->currentText());
    case ByDate:
        return dataManager_.dataByDate(dateEdit_->date().toString(QStringLiteral("yyyy-MM-dd")));
    case ByDateRange:
        return dataManager_.dataByDateRange(startDateEdit_->date().toString(QStringLiteral("yyyy-MM-dd")),
                                            endDateEdit_->date().toString(QStringLiteral("yyyy-MM-dd")));
    case ByLocationAndDateRange:
        return dataManager_.dataByLocationAndDateRange(locationComboBox_->currentText(),
                                                       startDateEdit_->date().toString(QStringLiteral("yyyy-MM-dd")),
                                                       endDateEdit_->date().toString(QStringLiteral("yyyy-MM-dd")));
    }
    return {};
}
