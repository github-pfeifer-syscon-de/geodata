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

#include "GeoEvents.hpp"

namespace psc::geo {
std::vector<std::shared_ptr<GeoEventsConfig>> GeoEventsConfig::services;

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

void
GeoEventsConfig::addListener(GeoEventListener* geoEventListener)
{
    for (auto* geoEventLsnr : m_geoEventListeners) {
        if (geoEventLsnr == geoEventListener) {
            std::cout << "Already listened!" << std::endl;
            return;
        }
    }
    m_geoEventListeners.push_back(geoEventListener);
}

void
GeoEventsConfig::removeListener(GeoEventListener* geoEventListener)
{
    for (auto iter = m_geoEventListeners.begin(); iter != m_geoEventListeners.end(); ) {
        auto* geoEventLsnr = *iter;
        if (geoEventLsnr == geoEventListener) {
            iter = m_geoEventListeners.erase(iter);
            break;
        }
        else {
            ++iter;
        }
    }
}

void
GeoEventsConfig::notifyGeoEvents(EventType eventType, const std::vector<PtrFeature>& events)
{
    if (m_geoEventListeners.empty()) {
        std::cout << "GeoEventsConfig::notifyGeoEvents"
                  << " eventType " << static_cast<int>(eventType)
                  << " events " << events.size()
                  << " No one is listening!" << std::endl;
        return;
    }
    for (auto* geoEventListener : m_geoEventListeners) {
        geoEventListener->notifyGeoEvents(eventType, events);
    }
}

void
GeoEventsConfig::notifyGeoError(EventType eventType, const std::string& msg)
{
    if (m_geoEventListeners.empty()) {
        std::cout << "GeoEventsConfig::notifyGeoError"
                  << " eventType " << static_cast<int>(eventType)
                  << " msg " << msg
                  << " No one is listening!" << std::endl;
        return;
    }
    for (auto* geoEventListener : m_geoEventListeners) {
        geoEventListener->notifyGeoError(eventType, msg);
    }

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
UsgsEventsConfig::getEvents()
{
    setLastQuery(); // remember last query
    auto msg = std::make_shared<SpoonMessageStream>(URL_PAST_DAY_HOST, URL_PAST_DAY_PATH);
    msg->signal_receive().connect(sigc::mem_fun(*this, &UsgsEventsConfig::onSignalReceived));
    m_spoonSession->send(msg);
}

Glib::ustring
UsgsEventsConfig::getId(const psc::geo::PtrProperties& props)
{
    return props->getString("code");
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
    msg->addQuery("limit", "20");
    msg->addQuery("minmag", "4");   // minimum magnitude
    msg->addQuery("format", "json");    // geojson looks fine for this
    auto dt = Glib::DateTime::create_now_utc();
    dt = dt.add_hours(-8);
    msg->addQuery("start", dt.format_iso8601());
    msg->signal_receive().connect(sigc::mem_fun(*this, &EmscEventsConfig::onSignalReceived));
    m_spoonSession->send(msg);
}

Glib::ustring
EmscEventsConfig::getId(const psc::geo::PtrProperties& props)
{
    return props->getString("source_id");
}


} /* namespace psc::geo */