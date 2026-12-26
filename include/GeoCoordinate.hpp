/* -*- Mode: c++; c-basic-offset: 4; tab-width: 4; coding: utf-8; -*-  */
/*
 * Copyright (C) 2023 RPf
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#pragma once

#include <glibmm.h>
#include <iostream>
#include <cmath>
#include <charconv>
#include <format>
#include <numbers>

class CoordRefSystem {
public:
    enum Value {
    None,
    CRS_84,    // noted in degree lon,lat
    EPSG_4326, // noted in degree lat,lon
    EPSG_3857  // noted in m lon,lat (web-mercator)
    };
    CoordRefSystem() = default;
    constexpr CoordRefSystem(Value refSysValue)
    : m_value(refSysValue)
    {
    }
    // Allow switch and comparisons. (we can have this or operator==)
    //constexpr operator Value() const
    //{
    //    return m_value;
    //}

    // any valid coord reference system
    constexpr operator bool() const
    {
        return m_value != None;
    }
    constexpr bool operator==(CoordRefSystem a) const
    {
        return m_value == a.m_value;
    }
    constexpr bool operator==(CoordRefSystem::Value val) const
    {
        return m_value == val;
    }
    constexpr bool operator!=(CoordRefSystem a) const
    {
        return m_value != a.m_value;
    }
    constexpr bool operator!=(CoordRefSystem::Value val) const
    {
        return m_value != val;
    }
    double toLinearLon(double value) const;
    double toLinearLat(double value) const;
    double fromLinearLon(double value) const;
    double fromLinearLat(double value) const;

    Glib::ustring identifier() const;
    static CoordRefSystem parse(const Glib::ustring& ref);
    bool is_latitude_first() const;
    static constexpr auto EARTH_RADI_WGS84_M{6378137.0};    // equator
    static constexpr auto EPSG3857_MIN{-std::numbers::pi * EARTH_RADI_WGS84_M};
    static constexpr auto EPSG3857_MAX{std::numbers::pi * EARTH_RADI_WGS84_M};
    friend std::ostream& operator<<(std::ostream& os, const CoordRefSystem& myRef) {
        os << myRef.identifier();
        return os;
    }

protected:
    static constexpr auto CRS_84_ID{"CRS:84"};
    static constexpr auto EPSG_4326_ID{"EPSG:4326"};
    static constexpr auto EPSG_3857_ID{"EPSG:3857"};
    static constexpr auto NONE_ID{"none"};

private:
    Value m_value{None};
};

class GeoCoordinate
{
public:
    GeoCoordinate() = default;
    GeoCoordinate(double lon, double lat, CoordRefSystem coordRefSys);
    GeoCoordinate(const GeoCoordinate& orig) = default;
    virtual ~GeoCoordinate() = default;

    double parseLatitude(const Glib::ustring& lat);
    double parseLongitude(const Glib::ustring& lon);
    double getLatitude() const;
    double getLongitude() const;
    void setLatitude(double lat);
    void setLongitude(double lon);
    void setCoordRefSystem(CoordRefSystem coordRef);
    CoordRefSystem getCoordRefSystem() const;
    Glib::ustring printValue(char separator = ',') const;
    GeoCoordinate convert(CoordRefSystem to) const;
    double getLinearLatitude() const;
    double getLinearLongitude() const;
    friend std::ostream& operator<<(std::ostream& os, const GeoCoordinate& myRef) {
        os << " lon "  << myRef.m_longitude << " lat " << myRef.m_latitude << myRef.m_coordRef;
        return os;
    }
    // parse by c-locale
    static double parseDouble(const Glib::ustring& sval);
    // format by c-locale
    static Glib::ustring formatDouble(double val, std::chars_format fmt = std::chars_format::fixed, int precision = 4);
    void set(bool longitude, double value) {
        if (longitude) {
            this->m_longitude = value;
        }
        else {
            this->m_latitude = value;
        }
    }
    void min(const GeoCoordinate& min) {
        m_longitude = std::min(min.m_longitude, m_longitude);
        m_latitude = std::min(min.m_latitude, m_latitude);
    }
    void max(const GeoCoordinate& max) {
        m_longitude = std::max(max.m_longitude, m_longitude);
        m_latitude = std::max(max.m_latitude, m_latitude);
    }
    auto floor() const ->GeoCoordinate {
        return GeoCoordinate{std::floor(m_longitude), std::floor(m_latitude), m_coordRef};
    }
    auto ceil() const ->GeoCoordinate {
        return GeoCoordinate{std::ceil(m_longitude), std::ceil(m_latitude), m_coordRef};
    }
    auto operator-(const GeoCoordinate& sub) const->GeoCoordinate {
        if (m_coordRef != sub.getCoordRefSystem()) {
            std::cerr << "GeoCoordinate::operator- using missmatch coordRefSystem"
                      << " this"  << m_coordRef.identifier()
                      << " sub " << sub.getCoordRefSystem().identifier() << std::endl;
        }
        return GeoCoordinate{m_longitude - sub.m_longitude, m_latitude - sub.m_latitude, m_coordRef};
    }
    auto operator+(const GeoCoordinate& add) const->GeoCoordinate {
        if (m_coordRef != add.getCoordRefSystem()) {
            std::cerr << "GeoCoordinate::operator+ using missmatch coordRefSystem"
                      << " this"  << m_coordRef.identifier()
                      << " sub " << add.getCoordRefSystem().identifier() << std::endl;
        }
        return GeoCoordinate{m_longitude + add.m_longitude, m_latitude + add.m_latitude, m_coordRef};
    }
    auto distance(const GeoCoordinate& sub) const->double {
        return std::hypot( m_longitude - sub.m_longitude, m_latitude - sub.m_latitude);
    }
    double estimatedSphereDistance(const GeoCoordinate& cord2); // will be meter

    void setDepthKm(double depthKm) {
        m_depthKm = depthKm;
    }
    double getDepthKm() const {
        return m_depthKm;
    }
    std::string toString() {
        auto str = std::format("lon {}, lat {}", m_longitude, m_latitude);
        if (m_depthKm != 0.0) {
            str += std::format(", depth {}km", m_depthKm);
        }
        return str;
    }
private:
    double m_longitude{};
    double m_latitude{};
    CoordRefSystem m_coordRef;
    double m_depthKm{};
};

class GeoBounds
{
public:
    GeoBounds() = default;
    GeoBounds(double westLon, double southLat, double eastLon, double northLat, CoordRefSystem coordRefSys);
    GeoBounds(const GeoCoordinate& westSouthLat, const GeoCoordinate& eastNorth);
    GeoBounds(const GeoBounds& orig) = default;
    virtual ~GeoBounds() = default;

    Glib::ustring printValue(char separator = ',') const;
    GeoBounds convert(CoordRefSystem to) const;
    // aka min
    GeoCoordinate& getWestSouth();
    GeoCoordinate getWestSouth() const;
    // aka max
    GeoCoordinate& getEastNorth();
    GeoCoordinate getEastNorth() const;
    void setWestSouth(GeoCoordinate& min);
    void setEastNorth(GeoCoordinate& max);
    // in inverse direction -> usable to get effective bounds after update
    void setLimits(CoordRefSystem coordRef = CoordRefSystem::CRS_84);
    void update(const GeoCoordinate& coord);
    void update(const GeoBounds& other);
    GeoCoordinate getDifference() const;

private:
    GeoCoordinate m_westSouth;
    GeoCoordinate m_eastNorth;
};

