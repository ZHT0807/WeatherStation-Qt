#pragma once

#include <QDateTime>
#include <QString>

enum class WeatherCondition {
    Clear,
    Cloudy,
    LightRain,
    HeavyRain,
    Thunderstorm,
    Fog,
    Haze,
    Snow,
    Hail,
    DustStorm
};

enum class WindDirection {
    NoWind,
    North,
    Northeast,
    East,
    Southeast,
    South,
    Southwest,
    West,
    Northwest
};

enum class ChartType {
    Line,
    Bar
};

enum class DataType {
    Temperature,
    Humidity,
    Pressure,
    UvIndex,
    Visibility,
    AirQuality,
    DewPoint,
    CloudCover
};

class WeatherData {
public:
    QDateTime timestamp;
    QString date;
    QString time;
    QString location;
    double temperature = 0.0;
    double humidity = 0.0;
    double pressure = 0.0;
    WeatherCondition weatherCondition = WeatherCondition::Clear;
    WindDirection windDirection = WindDirection::NoWind;
    double windSpeed = 0.0;
    double precipitation = 0.0;
    int uvIndex = 0;
    double visibility = 10.0;
    int airQuality = 50;
    double dewPoint = 0.0;
    double cloudCover = 0.0;

    WeatherData();
    WeatherData(const QString &loc,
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
                double cloud);

    void updateDateTimeStrings();
    QString weatherConditionText() const;
    QString windDirectionText() const;
    QString toFileLine() const;
    bool isValid() const;
    double valueFor(DataType type) const;

    static bool fromFileLine(const QString &line, WeatherData *data);
    static double calculateDewPoint(double temp, double hum);
    static QString weatherConditionText(WeatherCondition condition);
    static QString windDirectionText(WindDirection direction);
    static bool weatherConditionFromText(const QString &text, WeatherCondition *condition);
    static bool windDirectionFromText(const QString &text, WindDirection *direction);
    static QString dataTypeText(DataType type);
    static QString dataTypeUnit(DataType type);
};
