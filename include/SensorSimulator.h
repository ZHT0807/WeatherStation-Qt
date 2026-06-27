#pragma once

#include "WeatherData.h"

#include <QVector>

class SensorSimulator {
public:
    SensorSimulator();

    WeatherData collectData();
    const QVector<QString> &locations() const;

private:
    QVector<QString> locations_;
    qsizetype currentLocationIndex_ = 0;

    WeatherCondition generateWeatherCondition() const;
    WindDirection generateWindDirection(WeatherCondition condition) const;
    double generateTemperature(WeatherCondition condition) const;
    double generateHumidity(WeatherCondition condition) const;
    double generatePressure(WeatherCondition condition) const;
    double generateWindSpeed(WeatherCondition condition, WindDirection direction) const;
    double generatePrecipitation(WeatherCondition condition) const;
    int generateUVIndex(WeatherCondition condition) const;
    double generateVisibility(WeatherCondition condition) const;
    int generateAirQuality(WeatherCondition condition) const;
    double generateCloudCover(WeatherCondition condition) const;
};
