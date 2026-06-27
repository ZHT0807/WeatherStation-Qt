#include "WeatherData.h"

#include <QtMath>

WeatherData::WeatherData()
    : timestamp(QDateTime::currentDateTime()),
      location(QStringLiteral("未知"))
{
    updateDateTimeStrings();
}

WeatherData::WeatherData(const QString &loc,
                         double temp,
                         double hum,
                         double pres,
                         WeatherCondition cond,
                         WindDirection wdir,
                         double wspeed,
                         double prec,
                         int uv,
                         double vis,
                         int aqi,
                         double dew,
                         double cloud)
    : timestamp(QDateTime::currentDateTime()),
      location(loc),
      temperature(temp),
      humidity(hum),
      pressure(pres),
      weatherCondition(cond),
      windDirection(wdir),
      windSpeed(wspeed),
      precipitation(prec),
      uvIndex(uv),
      visibility(vis),
      airQuality(aqi),
      dewPoint(dew),
      cloudCover(cloud)
{
    updateDateTimeStrings();
}

void WeatherData::updateDateTimeStrings()
{
    if (!timestamp.isValid()) {
        timestamp = QDateTime::currentDateTime();
    }
    date = timestamp.date().toString(QStringLiteral("yyyy-MM-dd"));
    time = timestamp.time().toString(QStringLiteral("HH:mm:ss"));
}

QString WeatherData::weatherConditionText() const
{
    return weatherConditionText(weatherCondition);
}

QString WeatherData::windDirectionText() const
{
    return windDirectionText(windDirection);
}

QString WeatherData::toFileLine() const
{
    return QStringList{
        date,
        time,
        location,
        QString::number(temperature, 'f', 1),
        QString::number(humidity, 'f', 1),
        QString::number(pressure, 'f', 1),
        weatherConditionText(),
        windDirectionText(),
        QString::number(windSpeed, 'f', 1),
        QString::number(precipitation, 'f', 1),
        QString::number(uvIndex),
        QString::number(visibility, 'f', 1),
        QString::number(airQuality),
        QString::number(dewPoint, 'f', 1),
        QString::number(cloudCover, 'f', 1)
    }.join(QLatin1Char('|'));
}

bool WeatherData::fromFileLine(const QString &line, WeatherData *data)
{
    if (!data) {
        return false;
    }

    const QStringList parts = line.split(QLatin1Char('|'));
    if (parts.size() != 15) {
        return false;
    }

    WeatherCondition condition = WeatherCondition::Clear;
    WindDirection direction = WindDirection::NoWind;
    if (!weatherConditionFromText(parts[6], &condition) ||
        !windDirectionFromText(parts[7], &direction)) {
        return false;
    }

    bool ok = true;
    WeatherData parsed;
    parsed.date = parts[0].trimmed();
    parsed.time = parts[1].trimmed();
    parsed.location = parts[2].trimmed();
    parsed.temperature = parts[3].toDouble(&ok);
    if (!ok) return false;
    parsed.humidity = parts[4].toDouble(&ok);
    if (!ok) return false;
    parsed.pressure = parts[5].toDouble(&ok);
    if (!ok) return false;
    parsed.weatherCondition = condition;
    parsed.windDirection = direction;
    parsed.windSpeed = parts[8].toDouble(&ok);
    if (!ok) return false;
    parsed.precipitation = parts[9].toDouble(&ok);
    if (!ok) return false;
    parsed.uvIndex = parts[10].toInt(&ok);
    if (!ok) return false;
    parsed.visibility = parts[11].toDouble(&ok);
    if (!ok) return false;
    parsed.airQuality = parts[12].toInt(&ok);
    if (!ok) return false;
    parsed.dewPoint = parts[13].toDouble(&ok);
    if (!ok) return false;
    parsed.cloudCover = parts[14].toDouble(&ok);
    if (!ok) return false;

    parsed.timestamp = QDateTime::fromString(
        parsed.date + QLatin1Char(' ') + parsed.time,
        QStringLiteral("yyyy-MM-dd HH:mm:ss"));
    if (!parsed.timestamp.isValid()) {
        parsed.timestamp = QDateTime::currentDateTime();
        parsed.updateDateTimeStrings();
    }

    if (!parsed.isValid()) {
        return false;
    }

    *data = parsed;
    return true;
}

bool WeatherData::isValid() const
{
    if (temperature < -50.0 || temperature > 60.0) return false;
    if (humidity < 0.0 || humidity > 100.0) return false;
    if (pressure < 800.0 || pressure > 1100.0) return false;
    if (windSpeed < 0.0 || windSpeed > 100.0) return false;
    if (precipitation < 0.0 || precipitation > 500.0) return false;
    if (uvIndex < 0 || uvIndex > 15) return false;
    if (visibility <= 0.0 || visibility > 50.0) return false;
    if (airQuality < 0 || airQuality > 500) return false;
    if (dewPoint < -50.0 || dewPoint > 50.0) return false;
    if (cloudCover < 0.0 || cloudCover > 100.0) return false;
    if (weatherCondition == WeatherCondition::Clear && cloudCover > 30.0) return false;
    if (weatherCondition == WeatherCondition::Fog && visibility > 1.0) return false;
    if (weatherCondition == WeatherCondition::HeavyRain && precipitation < 10.0) return false;
    if (windDirection == WindDirection::NoWind && windSpeed > 0.1) return false;

    const double calculatedDewPoint = calculateDewPoint(temperature, humidity);
    if (qAbs(dewPoint - calculatedDewPoint) > 5.0) return false;

    return !location.trimmed().isEmpty() && !date.isEmpty() && !time.isEmpty();
}

double WeatherData::valueFor(DataType type) const
{
    switch (type) {
    case DataType::Temperature: return temperature;
    case DataType::Humidity: return humidity;
    case DataType::Pressure: return pressure;
    case DataType::UvIndex: return uvIndex;
    case DataType::Visibility: return visibility;
    case DataType::AirQuality: return airQuality;
    case DataType::DewPoint: return dewPoint;
    case DataType::CloudCover: return cloudCover;
    }
    return 0.0;
}

double WeatherData::calculateDewPoint(double temp, double hum)
{
    if (hum <= 0.0) {
        return -50.0;
    }

    const double a = 17.27;
    const double b = 237.7;
    const double alpha = ((a * temp) / (b + temp)) + qLn(hum / 100.0);
    return (b * alpha) / (a - alpha);
}

QString WeatherData::weatherConditionText(WeatherCondition condition)
{
    switch (condition) {
    case WeatherCondition::Clear: return QStringLiteral("晴朗");
    case WeatherCondition::Cloudy: return QStringLiteral("多云");
    case WeatherCondition::LightRain: return QStringLiteral("小雨");
    case WeatherCondition::HeavyRain: return QStringLiteral("大雨");
    case WeatherCondition::Thunderstorm: return QStringLiteral("雷阵雨");
    case WeatherCondition::Fog: return QStringLiteral("雾");
    case WeatherCondition::Haze: return QStringLiteral("霾");
    case WeatherCondition::Snow: return QStringLiteral("雪");
    case WeatherCondition::Hail: return QStringLiteral("冰雹");
    case WeatherCondition::DustStorm: return QStringLiteral("沙尘");
    }
    return QStringLiteral("未知");
}

QString WeatherData::windDirectionText(WindDirection direction)
{
    switch (direction) {
    case WindDirection::NoWind: return QStringLiteral("无风");
    case WindDirection::North: return QStringLiteral("北风");
    case WindDirection::Northeast: return QStringLiteral("东北风");
    case WindDirection::East: return QStringLiteral("东风");
    case WindDirection::Southeast: return QStringLiteral("东南风");
    case WindDirection::South: return QStringLiteral("南风");
    case WindDirection::Southwest: return QStringLiteral("西南风");
    case WindDirection::West: return QStringLiteral("西风");
    case WindDirection::Northwest: return QStringLiteral("西北风");
    }
    return QStringLiteral("未知");
}

bool WeatherData::weatherConditionFromText(const QString &text, WeatherCondition *condition)
{
    if (!condition) return false;
    static const QList<QPair<QString, WeatherCondition>> values = {
        {QStringLiteral("晴朗"), WeatherCondition::Clear},
        {QStringLiteral("多云"), WeatherCondition::Cloudy},
        {QStringLiteral("小雨"), WeatherCondition::LightRain},
        {QStringLiteral("大雨"), WeatherCondition::HeavyRain},
        {QStringLiteral("雷阵雨"), WeatherCondition::Thunderstorm},
        {QStringLiteral("雾"), WeatherCondition::Fog},
        {QStringLiteral("霾"), WeatherCondition::Haze},
        {QStringLiteral("雪"), WeatherCondition::Snow},
        {QStringLiteral("冰雹"), WeatherCondition::Hail},
        {QStringLiteral("沙尘"), WeatherCondition::DustStorm}
    };

    for (const auto &item : values) {
        if (item.first == text.trimmed()) {
            *condition = item.second;
            return true;
        }
    }
    return false;
}

bool WeatherData::windDirectionFromText(const QString &text, WindDirection *direction)
{
    if (!direction) return false;
    static const QList<QPair<QString, WindDirection>> values = {
        {QStringLiteral("无风"), WindDirection::NoWind},
        {QStringLiteral("北风"), WindDirection::North},
        {QStringLiteral("东北风"), WindDirection::Northeast},
        {QStringLiteral("东风"), WindDirection::East},
        {QStringLiteral("东南风"), WindDirection::Southeast},
        {QStringLiteral("南风"), WindDirection::South},
        {QStringLiteral("西南风"), WindDirection::Southwest},
        {QStringLiteral("西风"), WindDirection::West},
        {QStringLiteral("西北风"), WindDirection::Northwest}
    };

    for (const auto &item : values) {
        if (item.first == text.trimmed()) {
            *direction = item.second;
            return true;
        }
    }
    return false;
}

QString WeatherData::dataTypeText(DataType type)
{
    switch (type) {
    case DataType::Temperature: return QStringLiteral("温度");
    case DataType::Humidity: return QStringLiteral("湿度");
    case DataType::Pressure: return QStringLiteral("气压");
    case DataType::UvIndex: return QStringLiteral("紫外线指数");
    case DataType::Visibility: return QStringLiteral("能见度");
    case DataType::AirQuality: return QStringLiteral("空气质量");
    case DataType::DewPoint: return QStringLiteral("露点温度");
    case DataType::CloudCover: return QStringLiteral("云量");
    }
    return QStringLiteral("未知");
}

QString WeatherData::dataTypeUnit(DataType type)
{
    switch (type) {
    case DataType::Temperature: return QStringLiteral("℃");
    case DataType::Humidity: return QStringLiteral("%");
    case DataType::Pressure: return QStringLiteral("hPa");
    case DataType::UvIndex: return QString();
    case DataType::Visibility: return QStringLiteral("km");
    case DataType::AirQuality: return QStringLiteral("AQI");
    case DataType::DewPoint: return QStringLiteral("℃");
    case DataType::CloudCover: return QStringLiteral("%");
    }
    return QString();
}
