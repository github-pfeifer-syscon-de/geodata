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

#include "GenericGeo.hpp"

#include <Spoon.hpp>
#include <memory>
#include <vector>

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

    virtual void getEvents() = 0;
    virtual std::string getName() = 0;
    virtual Glib::ustring getId(const psc::geo::PtrProperties& props) = 0;

    static std::vector<std::shared_ptr<GeoEventsConfig>> getServices();
protected:
    static std::vector<std::shared_ptr<GeoEventsConfig>> services;
    std::vector<GeoEventListener*> m_geoEventListeners;
    void notifyGeoEvents(EventType eventType, const std::vector<PtrFeature>& events);
    void notifyGeoError(EventType eventType,  const std::string& msg);

};

using PtrGeoEventsConfig = std::shared_ptr<GeoEventsConfig>;


// this is a crude implementation and notifies only one listener (last passed getEvents)
class UsgsEventsConfig
: public GeoEventsConfig
{
public:
    UsgsEventsConfig();
    explicit UsgsEventsConfig(const UsgsEventsConfig& other) = delete;
    virtual ~UsgsEventsConfig() = default;
    static constexpr auto URL_PAST_DAY_HOST{"https://earthquake.usgs.gov"};
    static constexpr auto URL_PAST_DAY_PATH{"/earthquakes/feed/v1.0/summary/significant_day.geojson"};
    void onSignalReceived(const Glib::ustring& error, int status, SpoonMessageStream* message);
    std::string getName() override {
        return "Usgs";
    }
    Glib::ustring getId(const psc::geo::PtrProperties& props) override;

     void getEvents() override;
protected:
    std::unique_ptr<SpoonSession> m_spoonSession;
};

class EmscEventsConfig
    : public GeoEventsConfig
{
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

    void getEvents() override;
protected:
    std::unique_ptr<SpoonSession> m_spoonSession;
};


} /* namespace psc::geo */