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

#include <iostream>
#include <JsonHelper.hpp>
#include <GeoJson2.hpp>
#include <Log.hpp>
#include <algorithm>

#include "GeoEvents.hpp"

namespace psc::geo {

std::string
Value::toString()
{
    return m_unit->toString(m_value);
}

std::vector<std::shared_ptr<GeoEventsConfig>> GeoEventsConfig::services;

std::shared_ptr<Unit> GeoEventsConfig::defaultUnit = std::make_shared<Unit>();
std::shared_ptr<UnitDateISO> GeoEventsConfig::unitDateISO  = std::make_shared<UnitDateISO>();
std::shared_ptr<UnitKm> GeoEventsConfig::unitKm = std::make_shared<UnitKm>();
std::shared_ptr<UnitRichter> GeoEventsConfig::unitRichter = std::make_shared<UnitRichter>();
std::shared_ptr<UnitLink> GeoEventsConfig::unitLink = std::make_shared<UnitLink>();

std::vector<PtrGeoEventsConfig>
GeoEventsConfig::getServices()
{
    if (services.empty()) {
        auto usgsEventsConfig = std::make_shared<UsgsEventsConfig>();
        services.emplace_back(std::move(usgsEventsConfig));
        auto esmcEventsConfig = std::make_shared<EmscEventsConfig>();
        services.emplace_back(std::move(esmcEventsConfig));
    }
    return services;
}

std::string
Value::toString(LabelType labelType)
{
    using enum LabelType;
    switch (labelType) {
    case UsgsId:
        return "Usgs id";
    case EmscId:
        return "Emsc id";
    case Magnitude:
        return "Magnitude";
    case Time:
        return "Time";
    case Region:
        return "Region";
    case Link:
        return "Link";
    case Depth:
        return "Depth";
    default:
        return "?";
    }
}
void
GeoEventsConfig::addListener(GeoEventListener* geoEventListener)
{
    auto alreadyContained = std::ranges::find_if(m_geoEventListeners, [&](const auto& geoEventLsnr)->bool {
        return (geoEventLsnr == geoEventListener);
    });
    if (alreadyContained != m_geoEventListeners.end()) {
        std::cout << "Already listened!" << std::endl;
        return;
    }
    m_geoEventListeners.push_back(geoEventListener);
}

void
GeoEventsConfig::removeListener(GeoEventListener* geoEventListener)
{
    auto toRemove = std::ranges::remove_if(m_geoEventListeners,
        [&] (const psc::geo::GeoEventListener* geoEventLsnr) -> bool {
        return (geoEventLsnr == geoEventListener);
    });
    m_geoEventListeners.erase(toRemove.begin(), m_geoEventListeners.end());
}

bool
GeoEventsConfig::isListening(
      EventType eventType
    , const std::string& msg)
{
    if (m_geoEventListeners.empty()) {
        std::cout << "GeoEventsConfig::notifyGeoEvents"
                  << " eventType " << static_cast<int>(eventType)
                  << msg
                  << " no one is listening!" << std::endl;
        return false;
    }
    return true;
}

void
GeoEventsConfig::notifyGeoEvents(EventType eventType, const std::vector<PtrFeature>& events)
{
    isListening(eventType, std::format(" events {}", events.size()));
    std::ranges::for_each(m_geoEventListeners, [&] (psc::geo::GeoEventListener* geoEventLsnr) {
        geoEventLsnr->notifyGeoEvents(eventType, events);
    });
}

void
GeoEventsConfig::notifyGeoError(EventType eventType, const std::string& error)
{
    isListening(eventType, " error " + error);
    std::ranges::for_each(m_geoEventListeners, [&] (psc::geo::GeoEventListener* geoEventLsnr) {
        geoEventLsnr->notifyGeoError(eventType, error);
    });
}

// filter entries "manually"
void
GeoEventsConfig::filter(std::vector<PtrFeature>& feats)
{
    auto queryFrom = getQueryTimeLimit();
    auto rmRange = std::ranges::remove_if(feats
        , [&](const PtrFeature& feat)->bool {
       auto props = feat->getProperties();
       auto mag = props->getDouble(PROP_MAGNITUDE);
       if (mag < getMinMagnitude()) {
           return true;
       }
       auto dt = getDateTime(props);
       return (dt.compare(queryFrom) < 0);
   });
    feats.erase(rmRange.begin(), rmRange.end());
}

Glib::ustring
GeoEventsConfig::getInfo(const PtrProperties& props)
{
    Glib::ustring info;
    info.reserve(512);
    auto values = getValues(props);
    for (auto [key, value] : values) {
        info += Value::toString(key) + ": "
                   + value.toString() + "\n";
    }
    return info;
}

UsgsEventsConfig::UsgsEventsConfig()
: m_spoonSession{std::make_unique<SpoonSession>("Usgs events client")}
{
}

void
UsgsEventsConfig::onSignalReceived(const Glib::ustring& error, int status, SpoonMessageStream* message)
{
    std::string msg;
    if (error.empty() ) {
        if (status == SpoonMessage::OK) {
            auto* gstream = message->get_stream();
            if (gstream != nullptr) {
                try {
                    JsonHelper jsonHelper;
                    jsonHelper.load_data(gstream);
                    GeoJson2 geoJson2;
                    std::vector<PtrFeature> feats = geoJson2.read(jsonHelper);
                    filter(feats);
                    notifyGeoEvents(EventType::Quake, feats);
                    return;
                }
                catch (const std::exception& exc) {
                    msg = std::format("GeoEvent error read json/geo ", exc.what());
                }
            }
            else {
                 msg = "GeoEvent no stream!";
            }
        }
        else {
            msg = std::format("GeoEvent status {} {}", status, SpoonMessage::decodeStatus(status));
        }
    }
    else {
        msg = std::format("GeoEvent error {}", error);
    }
    notifyGeoError(EventType::Quake, msg);
}

Glib::DateTime
UsgsEventsConfig::getDateTime(const PtrProperties& props)
{
    auto unixTimeMs = std::chrono::milliseconds(props->getInteger(PROP_TIME));
    auto unixTimeSec = std::chrono::duration_cast<std::chrono::seconds>(unixTimeMs);
    return Glib::DateTime::create_now_utc(unixTimeSec.count());
}
/*
 id: 6000ufsm
   point lon -179.641 lat -21.8333
   string alert=green
   string code=6000ufsm
   string detail=https://earthquake.usgs.gov/earthquakes/feed/v1.0/detail/us6000ufsm.geojson
   double dmin=4.611
   int gap=20
   string ids=,us6000ufsm,
   double mag=6.4
   string magType=mww
   double mmi=2.128
   string net=us
   int nst=106
   string place=Fiji region
   double rms=0.98
   int sig=630
   string sources=,us,
   string status=reviewed
   int time=1796422557515
   string title=M 6.4 - Fiji region
   int tsunami=0
   string type=earthquake
   string types=,ground-failure,losspager,moment-tensor,origin,phase-data,shakemap,
   int updated=1796451642988
   string url=https://earthquake.usgs.gov/earthquakes/eventpage/us6000ufsm
   // the link states a depth of 571km no infos on this here
 */

std::map<LabelType, Value>
UsgsEventsConfig::getValues(const PtrProperties& props)
{
    std::map<LabelType, Value> ret;
    if (props->getType(PROP_CODE) == ValueType::String) {
        VALUE_TYPE idVal(props->getString(PROP_CODE));
        ret.emplace(std::make_pair(LabelType::UsgsId,
            Value{std::move(idVal), defaultUnit}));
    }
    VALUE_TYPE magn(props->getDouble(PROP_MAGNITUDE));
    ret.emplace(std::make_pair(LabelType::Magnitude,
        Value{std::move(magn), unitRichter}));
    if (props->getType(PROP_TIME) == ValueType::Integer) {
        auto dt = getDateTime(props);
        VALUE_TYPE time(dt ? dt.format_iso8601() : "");
        ret.emplace(std::make_pair(LabelType::Time,
            Value{std::move(time), unitDateISO}));
    }
    if (props->getType(PROP_PLACE) == ValueType::String) {
        VALUE_TYPE place(props->getString(PROP_PLACE));
        ret.emplace(std::make_pair(LabelType::Region,
            Value{std::move(place), defaultUnit}));
    }
    if (props->getType(PROP_URL) == ValueType::String) {
        VALUE_TYPE url(props->getString(PROP_URL));
        ret.emplace(std::make_pair(LabelType::Link,
            Value{ std::move(url), unitLink}));
    }
    return ret;
}

void
UsgsEventsConfig::getEvents()
{
    setLastQuery(); // remember last query
    const char* link{};
    const auto minMagnitude = getMinMagnitude();
    auto match = std::ranges::find_if(UsgsEventsConfig::usgs_links, [&] (const USGS_LINK& usgs_link) -> bool {
        return (usgs_link.magnMin < minMagnitude); // lookup link to match config
    });
    if (match != std::end(UsgsEventsConfig::usgs_links)) {
       link = match->link;
    }
    else {  // use last if none matched
        link = UsgsEventsConfig::usgs_links[sizeof(UsgsEventsConfig::usgs_links) - 1].link;
    }
    auto msg = std::make_shared<SpoonMessageStream>(URL_PAST_DAY_HOST, link);
    msg->signal_receive().connect(sigc::mem_fun(*this, &UsgsEventsConfig::onSignalReceived));
    m_spoonSession->send(msg);
}


Glib::ustring
UsgsEventsConfig::getId(const PtrProperties& props)
{
    return props->getString(PROP_CODE);
}

EmscEventsConfig::EmscEventsConfig()
: m_spoonSession{std::make_unique<SpoonSession>("Emsc events client")}
{

}

void
EmscEventsConfig::onSignalReceived(const Glib::ustring& error, int status, SpoonMessageStream* message)
{
    std::string msg;
    if (error.empty() ) {
        if (status == SpoonMessage::OK) {
            auto* gstream = message->get_stream();
            if (gstream != nullptr) {
                try {
                    JsonHelper jsonHelper;
                    jsonHelper.load_data(gstream);
                    GeoJson2 geoJson2;
                    std::vector<PtrFeature> feats = geoJson2.read(jsonHelper);
                    notifyGeoEvents(EventType::Quake, feats);
                    return;
                }
                catch (const std::exception& exc) {
                    msg = std::format("GeoEvent error read json/geo ", exc.what());
                }
            }
            else {
                msg = "GeoEvent no stream!";
            }
        }
        else {
            msg = std::format("GeoEvent status {} {}", status, SpoonMessage::decodeStatus(status));
        }
    }
    else {
        msg = std::format("GeoEvent error {}", error);
    }
    notifyGeoError(EventType::Quake, msg);
}

void
EmscEventsConfig::getEvents()
{
    setLastQuery(); // remember last query
    // to check parameters: https://seismicportal.eu/fdsn-wsevent.html
    auto msg = std::make_shared<SpoonMessageStream>(URL_ESMC_QUERY_HOST, URL_ESMC_QUERY_PATH);
    msg->addQuery("limit", std::to_string(m_countLimit));
    auto minMagnitude = std::format("{:.2f}", m_minMagnitude);
    msg->addQuery("minmag", minMagnitude);   // minimum magnitude
    msg->addQuery("format", "json");    // geojson looks fine for this
    auto dt = getQueryTimeLimit();
    msg->addQuery("start", dt.format_iso8601());
    msg->signal_receive().connect(sigc::mem_fun(*this, &EmscEventsConfig::onSignalReceived));
    m_spoonSession->send(msg);
}

void
EmscEventsConfig::webStreamNotification(gint type, const Glib::RefPtr<Glib::ByteArray>& data)
{
    if (data) {
        try {
            JsonHelper jsonHelper;
            jsonHelper.load_data(data);
            GeoJson2 geoJson2;
            auto root = jsonHelper.get_root_object();
            Glib::ustring action = json_object_get_string_member(root, "action");
            if (action == "create"
              ||action == "update") {   // we decide how to handle by id
                auto data = json_object_get_object_member(root, "data");
                GeoJson2 geoJson2;
                std::vector<PtrFeature> events = geoJson2.readObject(data);
                filter(events);     // as socket may return additional entries
                if (!events.empty()) {  // only bother if there is something
                    m_signal_event_subscribe.emit("", 0, EventType::Quake, events);
                }
            }
            else { // keep this as warn for now
                psc::log::Log::logAdd(psc::log::Level::Info, [&] {
                    return std::format("Expected action create not found was {}!", action);
                });
            }
        }
        catch (const std::exception& exc) {
            std::vector<PtrFeature> events;
            auto cdata = reinterpret_cast<const char*>(data->get_data());
            std::string sdata{cdata, data->size()};
            auto msg = std::format("Error {} parsing content \"{}\"", exc.what(), sdata);
            m_signal_event_subscribe.emit(msg, 0, EventType::Quake, events);
        }
    }
}

void
EmscEventsConfig::subscribe()
{
    if (!m_spoonStrm) {
        auto spoonmsg = std::make_shared<SpoonMessageWebSocket>(URL_ESMC_WEBSOCK_HOST, URL_ESMC_WEBSOCK_PATH);
        spoonmsg->signal_receive().connect([&] (const Glib::ustring& error, int status, const std::shared_ptr<SpoonWebSocketStream>& strm) {
            if (!error.empty() || status != SOUP_STATUS_SWITCHING_PROTOCOLS) {
                std::vector<PtrFeature> events;
                m_signal_event_subscribe.emit(error, status, EventType::Quake, events);
            }
            else {
                m_spoonStrm = strm;
                if (m_spoonStrm) {
                    m_spoonStrm->setKeepAliveIntervalSeconds(static_cast<guint>(m_websocketKeepAlive.count()));
                    m_spoonStrm->signal_receive_data().connect(sigc::mem_fun(*this, &EmscEventsConfig::webStreamNotification));
                }
            }
        });
        m_spoonSession->send(spoonmsg);
    }
}

SubscribeEvents::type_signal_subscription
EmscEventsConfig::signal_subscribe()
{
    return m_signal_event_subscribe;
}

Glib::ustring
EmscEventsConfig::getId(const PtrProperties& props)
{
    return props->getString(PROP_SOURCE_ID);
}

/* props:
 * point lon -90.312 lat 14.442
   string auth=INET
   double depth=3
   string evtype=ke
   string flynn_region=GUATEMALA
   string lastupdate=2026-12-05T12:29:20.703164Z
   double lat=14.442
   double lon=-90.312
   double mag=3.5
   string magtype=m
   string source_catalog=EMSC-RTS
   string source_id=2100163
   string time=2026-12-05T12:20:40.0Z
   string unid=20261205_0000163
 */
std::map<LabelType, Value>
EmscEventsConfig::getValues(const PtrProperties& props)
{
    std::map<LabelType, Value> ret;
    if (props->getType(PROP_UNID) == ValueType::String) {
        VALUE_TYPE idVal(props->getString(PROP_UNID));
        ret.emplace(std::make_pair(LabelType::EmscId,
                Value{std::move(idVal), defaultUnit}));
    }
    VALUE_TYPE magnVal(props->getDouble(PROP_MAGNITUDE));
    ret.emplace(std::make_pair(LabelType::Magnitude,
            Value{std::move(magnVal), unitRichter}));
    if (props->getType(PROP_TIME) == ValueType::String) {
        VALUE_TYPE timeVal(props->getString(PROP_TIME));
        ret.emplace(std::make_pair(LabelType::Time,
            Value{std::move(timeVal), unitDateISO}));
    }
    if (props->getType(PROP_REGION) == ValueType::String) {
        VALUE_TYPE placeVal(props->getString(PROP_REGION));
        ret.emplace(std::make_pair(LabelType::Region,
            Value{std::move(placeVal), defaultUnit}));
    }
    if (props->getType(PROP_UNID) == ValueType::String) {
        auto url = BASE_LINK + Glib::uri_escape_string(props->getString(PROP_UNID), {}, true);
        VALUE_TYPE urlVal(url);
        ret.emplace(std::make_pair(LabelType::Link,
            Value{std::move(urlVal), unitLink}));
    }
    if (props->isUseableAsDouble(PROP_DEPTH)) {
        VALUE_TYPE depthVal(props->getDouble(PROP_DEPTH));
        ret.emplace(std::make_pair(LabelType::Depth,
            Value{std::move(depthVal), unitKm}));
    }
    return ret;
}

Glib::DateTime
EmscEventsConfig::getDateTime(const PtrProperties& props)
{
    Glib::DateTime dt;
    if (props->getType(PROP_TIME) == ValueType::String) {
        auto isoTime = props->getString(PROP_TIME);
        dt = Glib::DateTime::create_from_iso8601(isoTime);
    }
    return dt;
}
} /* namespace psc::geo */