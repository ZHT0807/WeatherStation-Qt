#pragma once

#include "WeatherData.h"

#include <QVector>

class DataManager {
public:
    DataManager();

    bool addData(const WeatherData &data);
    const QVector<WeatherData> &allData() const;
    QVector<WeatherData> recentData(int count) const;
    QVector<WeatherData> dataByLocation(const QString &location) const;
    QVector<WeatherData> dataByDate(const QString &date) const;
    QVector<WeatherData> dataByDateRange(const QString &startDate, const QString &endDate) const;
    QVector<WeatherData> dataByLocationAndDate(const QString &location, const QString &date) const;
    QVector<WeatherData> dataByLocationAndDateRange(const QString &location,
                                                     const QString &startDate,
                                                     const QString &endDate) const;

    bool saveToFile();
    void loadFromFile();
    bool clearData();
    QString dataFilePath() const;
    QString logFilePath() const;

private:
    QVector<WeatherData> dataList_;
    QString dataFile_;
    QString logFile_;

    void logOperation(const WeatherData &data, const QString &message) const;
    static QString currentTimeString();
};
