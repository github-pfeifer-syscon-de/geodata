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
#include <variant>
#include <map>

#include "GenericGeo.hpp"
#include "Updateable.hpp"

namespace psc::geo {

enum class EventType
{
    Quake,
};

using VALUE_TYPE = std::variant<double, std::string>;

class Unit
{
public:
    Unit() = default;
    virtual ~Unit() = default;
    virtual std::string toString(const VALUE_TYPE& value) {
        if (std::holds_alternative<double>(value)) {
            auto dbl = std::get<double>(value);
            return Glib::ustring::sprintf("%.2lf", dbl);
        }
        if (std::holds_alternative<std::string>(value)) {
            auto str = std::get<std::string>(value);
            return str;
        }
        return "?";
    }
};

class UnitDateISO
: public Unit
{
public:
    UnitDateISO() = default;
    virtual ~UnitDateISO() = default;
    // use as is
};

class UnitKm
: public Unit
{
public:
    UnitKm() = default;
    virtual ~UnitKm() = default;

    std::string toString(const VALUE_TYPE& value) override {
        auto base = Unit::toString(value);
        base += " km";
        return base;
    }
};

class UnitRichter
: public Unit
{
public:
    UnitRichter() = default;
    virtual ~UnitRichter() = default;
    // use as is, could include variant
};

class UnitLink
: public Unit
{
public:
    UnitLink() = default;
    virtual ~UnitLink() = default;
    std::string toString(const VALUE_TYPE& value) override {
        auto base = Unit::toString(value);
        return "<a href=\"" + base + "\">" + base + "</a>";
    }
};

enum class LabelType
{
    UsgsId
    ,EmscId
    ,Magnitude
    ,Time
    ,Region
    ,Link
    ,Depth
};

class Value
{
public:
    Value(const VALUE_TYPE& value, const std::shared_ptr<Unit>& unit)
    : m_value{value}
    , m_unit{unit}
    {
    }
    virtual ~Value() = default;
    VALUE_TYPE m_value;
    std::shared_ptr<Unit> m_unit;
    VALUE_TYPE getValue() {
        return m_value;
    }
    std::shared_ptr<Unit> getUnit() {
        return m_unit;
    }
    std::string toString();
    static std::string toString(LabelType labelType);
};

class SubscribeEvents {
public:
    SubscribeEvents() = default;
    virtual ~SubscribeEvents() = default;

    using type_signal_subscription = sigc::signal<void(const std::string& error, int status, EventType eventType, const std::vector<PtrFeature>& events)>;
    type_signal_subscription signal_subscribe();
    virtual void subscribe() = 0;
    void unsubscribe();
    bool checkEventsSubscribed();
    template<typename Rep, typename Period>
    void setWebsocketKeepAlive(std::chrono::duration<Rep, Period> interval) {
        m_websocketKeepAlive = std::chrono::duration_cast<std::chrono::hours>(interval);
    }
    std::chrono::seconds getWebsocketKeepAlive()  {
        return m_websocketKeepAlive;
    }
    void onWebStreamCallback(const std::string& error, int status, const std::shared_ptr<SpoonWebSocketStream>& strm);
    void setSubscribeEventsInit(bool init) {
        m_init = init;
    }
    bool isSubscribeEventsInit() {
        return m_init;
    }
protected:
    virtual void webStreamNotification(gint type, const Glib::RefPtr<Glib::ByteArray>& data) = 0;

    std::chrono::seconds m_websocketKeepAlive{60};
    type_signal_subscription m_signal_subscription;
    std::shared_ptr<SpoonWebSocketStream> m_spoonStrm;
    bool m_init{true};
};


class GeoEventsConfig
: public Updateable
{
public:
    GeoEventsConfig() = default;
    explicit GeoEventsConfig(const GeoEventsConfig& other) = delete;
    virtual ~GeoEventsConfig() = default;

    using type_signal_events_notification = sigc::signal<void( EventType eventType, const std::string& error, const std::vector<PtrFeature>& events)>;
    type_signal_events_notification signal_events_notification() {
        return m_signal_events_notification;
    }

    static constexpr auto PROP_MAGNITUDE{"mag"};

    virtual void getEvents() = 0;
    virtual std::string getName() = 0;
    virtual Glib::ustring getId(const psc::geo::PtrProperties& props) = 0;
    /**
     * the settings are just an option not every service might support the completly e.g. Usgs will not contain events beyond whatever counts as day...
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
    Glib::DateTime getQueryTimeLimit() {
        auto nowUtc = Glib::DateTime::create_now_utc();
        auto queryHours = getQueryTimeRange();
        return nowUtc.add_hours(-static_cast<int>(queryHours.count()));
    }
    virtual Glib::DateTime getDateTime(const PtrProperties& props) = 0;
    virtual Glib::ustring getInfo(const PtrProperties& props);
    virtual std::map<LabelType, Value> getValues(const PtrProperties& props) = 0;
    static std::vector<std::string> getServiceIds();
    static std::shared_ptr<GeoEventsConfig> createService(const std::string& serviceId);
    static std::shared_ptr<Unit> defaultUnit;
    static std::shared_ptr<UnitDateISO> unitDateISO;
    static std::shared_ptr<UnitKm> unitKm;
    static std::shared_ptr<UnitRichter> unitRichter;
    static std::shared_ptr<UnitLink> unitLink;

protected:
    type_signal_events_notification m_signal_events_notification;
    void filter(std::vector<PtrFeature>& features);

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
    void onSignalReceived(const std::string& error, int status, SpoonMessageStream* message);
    static constexpr auto EVENTS_ID{"Usgs"};
    std::string getName() override {
        return EVENTS_ID;
    }
    static constexpr auto PROP_CODE{"code"};
    static constexpr auto PROP_TIME{"time"};
    static constexpr auto PROP_PLACE{"place"};
    static constexpr auto PROP_URL{"url"};
    Glib::ustring getId(const psc::geo::PtrProperties& props) override;
    Glib::DateTime getDateTime(const PtrProperties& props) override;
    static std::chrono::hours toHours(Glib::TimeSpan timeSpan) {
        auto us = std::chrono::duration<gint64, std::micro>(timeSpan);
        return std::chrono::duration_cast<std::chrono::hours>(us);
    }
    std::map<LabelType, Value> getValues(const PtrProperties& props) override;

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

    std::unique_ptr<SpoonSession> m_spoonSession;
};

class EmscEventsConfig
: public GeoEventsConfig
, public SubscribeEvents {
public:
    EmscEventsConfig();
    explicit EmscEventsConfig(const EmscEventsConfig& other) = delete;
    virtual ~EmscEventsConfig() = default;

    static constexpr auto EVENTS_ID{"Emsc"};
    static constexpr auto URL_ESMC_QUERY_HOST{"https://www.seismicportal.eu"};
    static constexpr auto URL_ESMC_QUERY_PATH{"/fdsnws/event/1/query"};
    static constexpr auto URL_ESMC_WEBSOCK_HOST{"wss://www.seismicportal.eu/"};
    static constexpr auto URL_ESMC_WEBSOCK_PATH{"standing_order/websocket"};
    void onSignalReceived(const std::string& error, int status, SpoonMessageStream* message);
    std::string getName() override {
        return EVENTS_ID;
    }
    Glib::ustring getId(const psc::geo::PtrProperties& props) override;
    static constexpr auto PROP_SOURCE_ID{"source_id"};
    static constexpr auto PROP_UNID{"unid"};
    static constexpr auto PROP_DEPTH{"depth"};
    static constexpr auto PROP_TIME{"time"};
    static constexpr auto PROP_REGION{"flynn_region"};
    // this link was found by hand, it may change over time...
    static constexpr auto BASE_LINK{"https://www.seismicportal.eu/eventdetails.html?unid="};
    std::map<LabelType, Value> getValues(const PtrProperties& props) override;

    void getEvents() override;
    // use this with signal_subscribe for notifications e.g. (don't call us, we call you)
    void subscribe() override;
protected:
     Glib::DateTime getDateTime(const PtrProperties& props) override;
    void webStreamNotification(gint type, const Glib::RefPtr<Glib::ByteArray>& data) override;

    std::unique_ptr<SpoonSession> m_spoonSession;
};


} /* namespace psc::geo */