#include "DataManager.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QTextStream>

#ifndef WEATHERSTATION_DATA_DIR
#define WEATHERSTATION_DATA_DIR "."
#endif

DataManager::DataManager()
    : dataFile_(QDir(QString::fromUtf8(WEATHERSTATION_DATA_DIR)).filePath(QStringLiteral("weather_data.txt"))),
      logFile_(QDir(QString::fromUtf8(WEATHERSTATION_DATA_DIR)).filePath(QStringLiteral("data_validation.log")))
{
    loadFromFile();
}

bool DataManager::addData(const WeatherData &data)
{
    if (!data.isValid()) {
        logOperation(data, QStringLiteral("无效数据未被保存"));
        return false;
    }

    dataList_.push_back(data);
    const bool saved = saveToFile();
    logOperation(data, saved ? QStringLiteral("数据添加成功") : QStringLiteral("数据添加成功，但保存失败"));
    return saved;
}

const QVector<WeatherData> &DataManager::allData() const
{
    return dataList_;
}

QVector<WeatherData> DataManager::recentData(int count) const
{
    const int safeCount = qMax(0, count);
    const int startIndex = qMax(0, dataList_.size() - safeCount);
    return dataList_.mid(startIndex);
}

QVector<WeatherData> DataManager::dataByLocation(const QString &location) const
{
    QVector<WeatherData> result;
    const QString trimmedLocation = location.trimmed();
    for (const WeatherData &data : dataList_) {
        if (data.location == trimmedLocation) {
            result.push_back(data);
        }
    }
    return result;
}

QVector<WeatherData> DataManager::dataByDate(const QString &date) const
{
    QVector<WeatherData> result;
    for (const WeatherData &data : dataList_) {
        if (data.date == date) {
            result.push_back(data);
        }
    }
    return result;
}

QVector<WeatherData> DataManager::dataByDateRange(const QString &startDate, const QString &endDate) const
{
    QVector<WeatherData> result;
    for (const WeatherData &data : dataList_) {
        if (data.date >= startDate && data.date <= endDate) {
            result.push_back(data);
        }
    }
    return result;
}

QVector<WeatherData> DataManager::dataByLocationAndDate(const QString &location, const QString &date) const
{
    QVector<WeatherData> result;
    const QString trimmedLocation = location.trimmed();
    for (const WeatherData &data : dataList_) {
        if (data.location == trimmedLocation && data.date == date) {
            result.push_back(data);
        }
    }
    return result;
}

QVector<WeatherData> DataManager::dataByLocationAndDateRange(const QString &location,
                                                             const QString &startDate,
                                                             const QString &endDate) const
{
    QVector<WeatherData> result;
    const QString trimmedLocation = location.trimmed();
    for (const WeatherData &data : dataList_) {
        if (data.location == trimmedLocation && data.date >= startDate && data.date <= endDate) {
            result.push_back(data);
        }
    }
    return result;
}

bool DataManager::saveToFile()
{
    QFile file(dataFile_);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate)) {
        logOperation(WeatherData(), QStringLiteral("数据保存失败"));
        return false;
    }

    QTextStream stream(&file);
    stream.setEncoding(QStringConverter::Utf8);
    stream << QStringLiteral("日期|时间|地点|温度(℃)|湿度(%)|气压(hPa)|天气状况|风向|风速(m/s)|降水(mm)|紫外线指数|能见度(km)|空气质量(AQI)|露点温度(℃)|云量(%)\n");
    for (const WeatherData &data : dataList_) {
        stream << data.toFileLine() << '\n';
    }

    logOperation(WeatherData(), QStringLiteral("数据保存成功"));
    return true;
}

void DataManager::loadFromFile()
{
    QFile file(dataFile_);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return;
    }

    QTextStream stream(&file);
    stream.setEncoding(QStringConverter::Utf8);
    dataList_.clear();

    bool headerSkipped = false;
    while (!stream.atEnd()) {
        QString line = stream.readLine();
        if (!headerSkipped) {
            headerSkipped = true;
            continue;
        }
        if (line.trimmed().isEmpty()) {
            continue;
        }

        WeatherData data;
        if (WeatherData::fromFileLine(line, &data)) {
            dataList_.push_back(data);
        } else {
            logOperation(data, QStringLiteral("加载到无效数据"));
        }
    }

    logOperation(WeatherData(), QStringLiteral("数据加载完成"));
}

bool DataManager::clearData()
{
    dataList_.clear();
    const bool saved = saveToFile();
    logOperation(WeatherData(), QStringLiteral("数据已清空"));
    return saved;
}

QString DataManager::dataFilePath() const
{
    return dataFile_;
}

QString DataManager::logFilePath() const
{
    return logFile_;
}

void DataManager::logOperation(const WeatherData &data, const QString &message) const
{
    QFile log(logFile_);
    if (!log.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Append)) {
        return;
    }

    QTextStream stream(&log);
    stream.setEncoding(QStringConverter::Utf8);
    stream << '[' << currentTimeString() << "] " << message;
    if (!data.location.trimmed().isEmpty() && data.location != QStringLiteral("未知")) {
        stream << " - 地点:" << data.location
               << " 温度:" << QString::number(data.temperature, 'f', 1)
               << " 天气:" << data.weatherConditionText();
    }
    stream << '\n';
}

QString DataManager::currentTimeString()
{
    return QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss"));
}
