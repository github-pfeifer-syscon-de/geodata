/* -*- Mode: c++; c-basic-offset: 4; tab-width: 4; coding: utf-8; -*-  */
/*
 * Copyright (C) 2026 RPf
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


#include <Spoon.hpp>
#include <memory>
#include <vector>
#include <chrono>

#include "GenericGeo.hpp"
#include "Updateable.hpp"

namespace psc::geo {

enum class EventType {
    Quake,
};

class GeoEventListener
{
public:
    GeoEventListener() = default;
    explicit GeoEventListener(const GeoEventListener& other) = delete;
    virtual ~GeoEventListener() = default;
    virtual void notifyGeoEvents(EventType eventType, const std::vector<PtrFeature>& events) = 0;
    virtual void notifyGeoError(EventType eventType, const std::string& error) = 0;
};


class GeoEventsConfig
: public Updateable
{
public:
    GeoEventsConfig() = default;
    explicit GeoEventsConfig(const GeoEventsConfig& other) = delete;
    virtual ~GeoEventsConfig() = default;

    void addListener(GeoEventListener* geoEventListener);
    void removeListener(GeoEventListener* geoEventListener);
    static constexpr auto PROP_MAGNITUDE{"mag"};

    virtual void getEvents() = 0;
    virtual std::string getName() = 0;
    virtual Glib::ustring getId(const psc::geo::PtrProperties& props) = 0;
    /**
     * the settings are just an option not every service cares about them
     **/
    void setCountLimit(int32_t countLimit) {
        m_countLimit = countLimit;
    }
    int32_t getCountLimit() {
        return m_countLimit;
    }
    double getMinMagnitude() {
        return m_minMagnitude;
    }
    void setMinMagnitude(double minMagnitude) {
        m_minMagnitude = minMagnitude;
    }
    template<typename Rep, typename Period>
    void setQueryTimeRange(std::chrono::duration<Rep, Period> interval) {
        m_queryTimeRange = std::chrono::duration_cast<std::chrono::hours>(interval);
    }
    std::chrono::hours getQueryTimeRange()  {
        return m_queryTimeRange;
    }
    virtual Glib::ustring getInfo(const PtrProperties& props) = 0;
    static std::vector<std::shared_ptr<GeoEventsConfig>> getServices();
protected:
    static std::vector<std::shared_ptr<GeoEventsConfig>> services;
    std::vector<GeoEventListener*> m_geoEventListeners;
    bool isListening(EventType eventType, const std::string& msg);
    void notifyGeoEvents(EventType eventType, const std::vector<PtrFeature>& events);
    void notifyGeoError(EventType eventType,  const std::string& msg);
    std::chrono::hours m_queryTimeRange{12};
    int32_t m_countLimit{50};
    double m_minMagnitude{4.0};

};

using PtrGeoEventsConfig = std::shared_ptr<GeoEventsConfig>;

struct USGS_LINK {
    const double magnMin;
    const char* link;
};


class UsgsEventsConfig
: public GeoEventsConfig
{
public:
    UsgsEventsConfig();
    explicit UsgsEventsConfig(const UsgsEventsConfig& other) = delete;
    virtual ~UsgsEventsConfig() = default;
    static constexpr auto URL_PAST_DAY_HOST{"https://earthquake.usgs.gov"};
    void onSignalReceived(const Glib::ustring& error, int status, SpoonMessageStream* message);
    std::string getName() override {
        return "Usgs";
    }
    static constexpr auto PROP_CODE{"code"};
    static constexpr auto PROP_TIME{"time"};
    static constexpr auto PROP_PLACE{"place"};
    static constexpr auto PROP_URL{"url"};
    static constexpr auto MS_TO_SEC{1000l};
    Glib::ustring getId(const psc::geo::PtrProperties& props) override;
    Glib::ustring getInfo(const PtrProperties& props) override;
    static Glib::DateTime getDateTime(const PtrProperties& props);
    static std::chrono::hours toHours(Glib::TimeSpan timeSpan) {
        return std::chrono::hours(timeSpan / G_TIME_SPAN_HOUR);
    }
     void getEvents() override;
    static constexpr USGS_LINK usgs_links[] {
        USGS_LINK {
            .magnMin{4.5},
            .link {"/earthquakes/feed/v1.0/summary/4.5_day.geojson"},
        },
        USGS_LINK {
            .magnMin{2.5},
            .link{"/earthquakes/feed/v1.0/summary/2.5_day.geojson"},
        },
        USGS_LINK {
            .magnMin{1.0},
            .link{"/earthquakes/feed/v1.0/summary/1.0_day.geojson"},
        },
    };

protected:
    void filter(std::vector<PtrFeature>& features);

    std::unique_ptr<SpoonSession> m_spoonSession;
};

class EmscEventsConfig
    : public GeoEventsConfig {
public:
    EmscEventsConfig();
    explicit EmscEventsConfig(const EmscEventsConfig& other) = delete;
    virtual ~EmscEventsConfig() = default;

    static constexpr auto URL_ESMC_QUERY_HOST{"https://www.seismicportal.eu"};
    static constexpr auto URL_ESMC_QUERY_PATH{"/fdsnws/event/1/query"};
    void onSignalReceived(const Glib::ustring& error, int status, SpoonMessageStream* message);
    std::string getName() override {
        return "Emsc";
    }
    Glib::ustring getId(const psc::geo::PtrProperties& props) override;
    static constexpr auto PROP_SOURCE_ID{"source_id"};
    static constexpr auto PROP_UNID{"unid"};
    static constexpr auto PROP_DEPTH{"depth"};
    static constexpr auto PROP_TIME{"time"};
    static constexpr auto PROP_REGION{"flynn_region"};

    Glib::ustring getInfo(const PtrProperties& props) override;

    void getEvents() override;
protected:
    std::unique_ptr<SpoonSession> m_spoonSession;
};


} /* namespace psc::geo */