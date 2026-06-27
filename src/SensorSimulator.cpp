#include "SensorSimulator.h"

#include <QDateTime>
#include <QRandomGenerator>

#include <algorithm>

namespace {
int randomInt(int minValue, int maxValue)
{
    return QRandomGenerator::global()->bounded(minValue, maxValue + 1);
}

double randomWave()
{
    return randomInt(-50, 49) / 10.0;
}
}

SensorSimulator::SensorSimulator()
    : locations_{
          QStringLiteral("北京"), QStringLiteral("上海"), QStringLiteral("广州"), QStringLiteral("深圳"),
          QStringLiteral("成都"), QStringLiteral("重庆"), QStringLiteral("武汉"), QStringLiteral("西安"),
          QStringLiteral("杭州"), QStringLiteral("南京"), QStringLiteral("天津"), QStringLiteral("苏州"),
          QStringLiteral("郑州"), QStringLiteral("长沙"), QStringLiteral("青岛"), QStringLiteral("沈阳"),
          QStringLiteral("宁波"), QStringLiteral("东莞"), QStringLiteral("合肥"), QStringLiteral("福州"),
          QStringLiteral("厦门"), QStringLiteral("哈尔滨"), QStringLiteral("济南"), QStringLiteral("长春"),
          QStringLiteral("大连"), QStringLiteral("昆明"), QStringLiteral("太原"), QStringLiteral("南宁"),
          QStringLiteral("南昌"), QStringLiteral("石家庄"), QStringLiteral("贵阳"), QStringLiteral("兰州"),
          QStringLiteral("呼和浩特"), QStringLiteral("银川"), QStringLiteral("西宁"), QStringLiteral("海口"),
          QStringLiteral("三亚"), QStringLiteral("珠海"), QStringLiteral("中山"), QStringLiteral("惠州"),
          QStringLiteral("无锡"), QStringLiteral("常州"), QStringLiteral("南通"), QStringLiteral("绍兴"),
          QStringLiteral("温州"), QStringLiteral("泉州"), QStringLiteral("烟台"), QStringLiteral("潍坊"),
          QStringLiteral("临沂"), QStringLiteral("徐州")
      }
{
}

WeatherData SensorSimulator::collectData()
{
    if (locations_.isEmpty()) {
        return WeatherData();
    }

    const QString location = locations_.at(currentLocationIndex_);
    currentLocationIndex_ = (currentLocationIndex_ + 1) % locations_.size();

    const WeatherCondition condition = generateWeatherCondition();
    const double temperature = generateTemperature(condition);
    const double humidity = generateHumidity(condition);
    const double pressure = generatePressure(condition);
    const WindDirection windDirection = generateWindDirection(condition);
    const double windSpeed = generateWindSpeed(condition, windDirection);
    const double precipitation = generatePrecipitation(condition);
    const int uvIndex = generateUVIndex(condition);
    const double visibility = generateVisibility(condition);
    const int airQuality = generateAirQuality(condition);
    const double dewPoint = WeatherData::calculateDewPoint(temperature, humidity);
    const double cloudCover = generateCloudCover(condition);

    return WeatherData(location, temperature, humidity, pressure, condition, windDirection,
                       windSpeed, precipitation, uvIndex, visibility, airQuality, dewPoint,
                       cloudCover);
}

const QVector<QString> &SensorSimulator::locations() const
{
    return locations_;
}

WeatherCondition SensorSimulator::generateWeatherCondition() const
{
    const int month = QDate::currentDate().month();
    const int r = randomInt(0, 99);

    if (month >= 3 && month <= 5) {
        if (r < 40) return WeatherCondition::Clear;
        if (r < 60) return WeatherCondition::Cloudy;
        if (r < 75) return WeatherCondition::LightRain;
        if (r < 85) return WeatherCondition::HeavyRain;
        if (r < 90) return WeatherCondition::Thunderstorm;
        if (r < 95) return WeatherCondition::Haze;
        return WeatherCondition::DustStorm;
    }

    if (month >= 6 && month <= 8) {
        if (r < 30) return WeatherCondition::Clear;
        if (r < 50) return WeatherCondition::Cloudy;
        if (r < 70) return WeatherCondition::LightRain;
        if (r < 85) return WeatherCondition::HeavyRain;
        if (r < 95) return WeatherCondition::Thunderstorm;
        return WeatherCondition::Hail;
    }

    if (month >= 9 && month <= 11) {
        if (r < 50) return WeatherCondition::Clear;
        if (r < 70) return WeatherCondition::Cloudy;
        if (r < 85) return WeatherCondition::LightRain;
        if (r < 90) return WeatherCondition::HeavyRain;
        if (r < 95) return WeatherCondition::Fog;
        return WeatherCondition::Haze;
    }

    if (r < 40) return WeatherCondition::Clear;
    if (r < 70) return WeatherCondition::Cloudy;
    if (r < 85) return WeatherCondition::Snow;
    if (r < 95) return WeatherCondition::Fog;
    return WeatherCondition::Haze;
}

WindDirection SensorSimulator::generateWindDirection(WeatherCondition condition) const
{
    if (condition == WeatherCondition::DustStorm) {
        return static_cast<WindDirection>(static_cast<int>(WindDirection::North) + randomInt(0, 2));
    }
    if (condition == WeatherCondition::Thunderstorm) {
        return static_cast<WindDirection>(static_cast<int>(WindDirection::South) + randomInt(0, 3));
    }
    if (randomInt(0, 9) == 0) {
        return WindDirection::NoWind;
    }
    return static_cast<WindDirection>(static_cast<int>(WindDirection::North) + randomInt(0, 7));
}

double SensorSimulator::generateTemperature(WeatherCondition condition) const
{
    double baseTemp = 0.0;
    switch (condition) {
    case WeatherCondition::Clear: baseTemp = 15 + randomInt(0, 24); break;
    case WeatherCondition::Cloudy: baseTemp = 10 + randomInt(0, 19); break;
    case WeatherCondition::LightRain: baseTemp = 5 + randomInt(0, 14); break;
    case WeatherCondition::HeavyRain: baseTemp = randomInt(0, 9); break;
    case WeatherCondition::Thunderstorm: baseTemp = 15 + randomInt(0, 14); break;
    case WeatherCondition::Fog: baseTemp = -5 + randomInt(0, 14); break;
    case WeatherCondition::Haze: baseTemp = -5 + randomInt(0, 19); break;
    case WeatherCondition::Snow: baseTemp = -10 + randomInt(0, 9); break;
    case WeatherCondition::Hail: baseTemp = randomInt(0, 9); break;
    case WeatherCondition::DustStorm: baseTemp = 10 + randomInt(0, 24); break;
    }
    return std::clamp(baseTemp + randomWave(), -50.0, 60.0);
}

double SensorSimulator::generateHumidity(WeatherCondition condition) const
{
    double baseHumidity = 0.0;
    switch (condition) {
    case WeatherCondition::Clear: baseHumidity = 30 + randomInt(0, 39); break;
    case WeatherCondition::Cloudy: baseHumidity = 50 + randomInt(0, 29); break;
    case WeatherCondition::LightRain: baseHumidity = 70 + randomInt(0, 19); break;
    case WeatherCondition::HeavyRain: baseHumidity = 80 + randomInt(0, 14); break;
    case WeatherCondition::Thunderstorm: baseHumidity = 70 + randomInt(0, 24); break;
    case WeatherCondition::Fog: baseHumidity = 85 + randomInt(0, 9); break;
    case WeatherCondition::Haze: baseHumidity = 60 + randomInt(0, 29); break;
    case WeatherCondition::Snow: baseHumidity = 60 + randomInt(0, 29); break;
    case WeatherCondition::Hail: baseHumidity = 70 + randomInt(0, 19); break;
    case WeatherCondition::DustStorm: baseHumidity = 30 + randomInt(0, 39); break;
    }
    return std::clamp(baseHumidity + randomInt(-10, 9), 0.0, 100.0);
}

double SensorSimulator::generatePressure(WeatherCondition condition) const
{
    double basePressure = 1010.0;
    switch (condition) {
    case WeatherCondition::Clear: basePressure = 1015 + randomInt(0, 9); break;
    case WeatherCondition::Cloudy: basePressure = 1010 + randomInt(0, 9); break;
    case WeatherCondition::LightRain: basePressure = 1000 + randomInt(0, 14); break;
    case WeatherCondition::HeavyRain: basePressure = 990 + randomInt(0, 14); break;
    case WeatherCondition::Thunderstorm: basePressure = 980 + randomInt(0, 19); break;
    case WeatherCondition::Fog: basePressure = 1010 + randomInt(0, 9); break;
    case WeatherCondition::Haze: basePressure = 1015 + randomInt(0, 9); break;
    case WeatherCondition::Snow: basePressure = 1010 + randomInt(0, 14); break;
    case WeatherCondition::Hail: basePressure = 1000 + randomInt(0, 14); break;
    case WeatherCondition::DustStorm: basePressure = 1005 + randomInt(0, 14); break;
    }
    return std::clamp(basePressure + randomWave(), 800.0, 1100.0);
}

double SensorSimulator::generateWindSpeed(WeatherCondition condition, WindDirection direction) const
{
    if (direction == WindDirection::NoWind) {
        return 0.0;
    }

    double baseSpeed = 0.0;
    switch (condition) {
    case WeatherCondition::Clear: baseSpeed = 1 + randomInt(0, 4); break;
    case WeatherCondition::Cloudy: baseSpeed = 2 + randomInt(0, 5); break;
    case WeatherCondition::LightRain: baseSpeed = 3 + randomInt(0, 6); break;
    case WeatherCondition::HeavyRain: baseSpeed = 5 + randomInt(0, 9); break;
    case WeatherCondition::Thunderstorm: baseSpeed = 10 + randomInt(0, 14); break;
    case WeatherCondition::Fog: baseSpeed = 1 + randomInt(0, 3); break;
    case WeatherCondition::Haze: baseSpeed = 2 + randomInt(0, 4); break;
    case WeatherCondition::Snow: baseSpeed = 3 + randomInt(0, 6); break;
    case WeatherCondition::Hail: baseSpeed = 5 + randomInt(0, 9); break;
    case WeatherCondition::DustStorm: baseSpeed = 8 + randomInt(0, 16); break;
    }
    return std::clamp(baseSpeed + randomWave(), 0.1, 100.0);
}

double SensorSimulator::generatePrecipitation(WeatherCondition condition) const
{
    switch (condition) {
    case WeatherCondition::Clear: return 0.0;
    case WeatherCondition::Cloudy: return randomInt(0, 9) / 10.0;
    case WeatherCondition::LightRain: return 1 + randomInt(0, 9);
    case WeatherCondition::HeavyRain: return 10 + randomInt(0, 39);
    case WeatherCondition::Thunderstorm: return 5 + randomInt(0, 29);
    case WeatherCondition::Fog: return randomInt(0, 4) / 10.0;
    case WeatherCondition::Haze: return 0.0;
    case WeatherCondition::Snow: return 1 + randomInt(0, 14);
    case WeatherCondition::Hail: return 5 + randomInt(0, 19);
    case WeatherCondition::DustStorm: return 0.0;
    }
    return 0.0;
}

int SensorSimulator::generateUVIndex(WeatherCondition condition) const
{
    switch (condition) {
    case WeatherCondition::Clear: return 5 + randomInt(0, 5);
    case WeatherCondition::Cloudy: return 3 + randomInt(0, 4);
    case WeatherCondition::LightRain: return 2 + randomInt(0, 3);
    case WeatherCondition::HeavyRain: return 1 + randomInt(0, 2);
    case WeatherCondition::Thunderstorm: return 2 + randomInt(0, 3);
    case WeatherCondition::Fog: return 1 + randomInt(0, 2);
    case WeatherCondition::Haze: return 3 + randomInt(0, 3);
    case WeatherCondition::Snow: return 2 + randomInt(0, 3);
    case WeatherCondition::Hail: return 2 + randomInt(0, 2);
    case WeatherCondition::DustStorm: return 4 + randomInt(0, 4);
    }
    return 0;
}

double SensorSimulator::generateVisibility(WeatherCondition condition) const
{
    switch (condition) {
    case WeatherCondition::Clear: return 10 + randomInt(0, 19);
    case WeatherCondition::Cloudy: return 5 + randomInt(0, 9);
    case WeatherCondition::LightRain: return 2 + randomInt(0, 7);
    case WeatherCondition::HeavyRain: return 0.5 + randomInt(0, 3);
    case WeatherCondition::Thunderstorm: return 0.3 + randomInt(0, 2);
    case WeatherCondition::Fog: return 0.1 + randomInt(0, 8) / 10.0;
    case WeatherCondition::Haze: return 1 + randomInt(0, 5);
    case WeatherCondition::Snow: return 0.5 + randomInt(0, 5);
    case WeatherCondition::Hail: return 0.3 + randomInt(0, 3);
    case WeatherCondition::DustStorm: return 0.1 + randomInt(0, 2);
    }
    return 10.0;
}

int SensorSimulator::generateAirQuality(WeatherCondition condition) const
{
    switch (condition) {
    case WeatherCondition::Clear: return 20 + randomInt(0, 59);
    case WeatherCondition::Cloudy: return 30 + randomInt(0, 69);
    case WeatherCondition::LightRain: return 20 + randomInt(0, 49);
    case WeatherCondition::HeavyRain: return 10 + randomInt(0, 39);
    case WeatherCondition::Thunderstorm: return 30 + randomInt(0, 69);
    case WeatherCondition::Fog: return 50 + randomInt(0, 99);
    case WeatherCondition::Haze: return 100 + randomInt(0, 149);
    case WeatherCondition::Snow: return 30 + randomInt(0, 69);
    case WeatherCondition::Hail: return 40 + randomInt(0, 79);
    case WeatherCondition::DustStorm: return 150 + randomInt(0, 199);
    }
    return 50;
}

double SensorSimulator::generateCloudCover(WeatherCondition condition) const
{
    switch (condition) {
    case WeatherCondition::Clear: return randomInt(0, 20);
    case WeatherCondition::Cloudy: return 60 + randomInt(0, 35);
    case WeatherCondition::LightRain: return 70 + randomInt(0, 25);
    case WeatherCondition::HeavyRain: return 80 + randomInt(0, 15);
    case WeatherCondition::Thunderstorm: return 90 + randomInt(0, 10);
    case WeatherCondition::Fog: return 50 + randomInt(0, 40);
    case WeatherCondition::Haze: return 40 + randomInt(0, 50);
    case WeatherCondition::Snow: return 70 + randomInt(0, 25);
    case WeatherCondition::Hail: return 80 + randomInt(0, 15);
    case WeatherCondition::DustStorm: return 30 + randomInt(0, 60);
    }
    return 0.0;
}
