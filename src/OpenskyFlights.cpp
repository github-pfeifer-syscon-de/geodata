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

#include "Spoon.hpp"
#include "OpenskyFlights.hpp"


OpenskyRequest::OpenskyRequest()
: SpoonMessageStream(REQUEST_HOST, REQUEST_PATH)
{
}

OpenskyFlight::OpenskyFlight()
: Flight()
{
}

bool
OpenskyFlight::isValue(JsonArray* state, IDX_FLD idxFld, guint stateLen)
{
    auto idx = FLD_IDX(idxFld);
    return idx < stateLen && !static_cast<bool>(json_array_get_null_element(state, idx));
}

double
OpenskyFlight::getDouble(JsonArray* state, IDX_FLD idx, guint stateLen)
{
    if (isValue(state, idx, stateLen)) {
        const auto alt = json_array_get_double_element(state, FLD_IDX(idx));
        return alt;
    }
    return 0.0;
}

std::string
OpenskyFlight::getString(JsonArray* state, IDX_FLD idx, guint stateLen)
{
    if (isValue(state, idx, stateLen)) {
        auto str = json_array_get_string_element(state, FLD_IDX(idx));
        if (str != nullptr) {
            return str;
        }
    }
    return "";
}

bool
OpenskyFlight::getBoolean(JsonArray* state, IDX_FLD idx, guint stateLen)
{
    if (isValue(state, idx, stateLen)) {
        auto gboolean = json_array_get_boolean_element(state, FLD_IDX(idx));
        return static_cast<bool>(gboolean);
    }
    return false;
}

void
OpenskyFlight::parse(JsonArray* state)
{
    const auto stateLen = json_array_get_length(state);
    setIcao24( json_array_get_string_element(state, FLD_IDX(IDX_FLD::ICAO24)));
    setCallsign(getString(state, IDX_FLD::CALLSIGN, stateLen));
    setOriginCountry(getString(state, IDX_FLD::COUNTRY, stateLen));
    if (isValue(state, IDX_FLD::TIME_POS, stateLen)) {
        const auto time = json_array_get_int_element(state, FLD_IDX(IDX_FLD::TIME_POS));
        setTimePosition(Glib::DateTime::create_now_utc(time));
    }
    if (isValue(state, IDX_FLD::CONTACT, stateLen)) {
        auto contact= json_array_get_int_element(state, FLD_IDX(IDX_FLD::CONTACT));
        setLastContact(Glib::DateTime::create_now_utc(contact));
    }
    if (isValue(state, IDX_FLD::LONGITUDE, stateLen)
     && isValue(state, IDX_FLD::LATITUDE, stateLen)) {
        const auto lon = getDouble(state, IDX_FLD::LONGITUDE, stateLen);
        const auto lat = getDouble(state, IDX_FLD::LATITUDE, stateLen);
        GeoCoordinate coord = GeoCoordinate(lon, lat, CoordRefSystem(CoordRefSystem::Value::CRS_84));
        setPosition(coord);
    }
    setBaroAltitude(getDouble(state, IDX_FLD::BARO_ALTITUDE, stateLen));
    setOnGround(getBoolean(state, IDX_FLD::ON_GROUND, stateLen));
    setVelocity(getDouble(state, IDX_FLD::VELOCITY, stateLen));
    setTrack(getDouble(state, IDX_FLD::TRACK, stateLen));
    setVerticalRate(getDouble(state, IDX_FLD::VERTICAL_RATE, stateLen));
    setGeoAltitude(getDouble(state, IDX_FLD::GEO_ALTITUDE, stateLen));
    setSquake(getString(state, IDX_FLD::SQUAKE, stateLen));
    setSpecialPurposeIndicator(getBoolean(state, IDX_FLD::SPI, stateLen));
    if (isValue(state, IDX_FLD::POSITION_SRC, stateLen)) {
        setPositonSource(static_cast<int>(json_array_get_int_element(state, FLD_IDX(IDX_FLD::POSITION_SRC))));
    }
    if (isValue(state, IDX_FLD::CATEGORY, stateLen)) {
        setCategory(static_cast<int>(json_array_get_int_element(state, FLD_IDX(IDX_FLD::CATEGORY))));
    }
}


OpenskyFlights::OpenskyFlights()
: Flights()
{
}

void
OpenskyFlights::query(GeoBounds& bounds)
{
    setLastQuery();
    const auto& westSouth = bounds.getWestSouth();
    const auto& eastNorth = bounds.getEastNorth();
    auto req = std::make_shared<OpenskyRequest>();
    req->addQuery("lamin", GeoCoordinate::formatDouble(westSouth.getLatitude()));
    req->addQuery("lomin", GeoCoordinate::formatDouble(westSouth.getLongitude()));
    req->addQuery("lamax", GeoCoordinate::formatDouble(eastNorth.getLatitude()));
    req->addQuery("lomax", GeoCoordinate::formatDouble(eastNorth.getLongitude()));
    req->signal_receive().connect(sigc::mem_fun(*this, &OpenskyFlights::notify));
    getSpoonSession()->send(req);
}

std::string
OpenskyFlights::getServiceName()
{
    return SERVICE_NAME;
}


void
OpenskyFlights::notify(const Glib::ustring& error, int status, SpoonMessageStream* message)
{
    if (error != "" || status != SpoonMessage::OK) {
        notifyAll(error, status);
    }
    else {
        auto openskyRequest = dynamic_cast<OpenskyRequest*>(message);
        if (openskyRequest != nullptr) {
            std::vector<PtrFlight> flights;
            flights.reserve(32);
            try {
                JsonHelper jsonHelper;
                auto strm = openskyRequest->get_stream();
                jsonHelper.load_data(strm);
                //auto parser = json_parser_new();
                //GError *error{};
                //GCancellable cancel;  will not be cancelable
                //json_parser_load_from_stream(parser, strm, nullptr, &error);
                //if (error != nullptr) {
                //JsonNode* rootNode = json_parser_get_root(parser);
                //JsonObject* rootObj = json_node_get_object(rootNode);
                JsonObject* rootObj = jsonHelper.get_root_object();
                auto states = json_object_get_array_member(rootObj, "states");
                int statesLen = json_array_get_length(states);
                for (int iState = 0; iState < statesLen; ++iState) {
                    JsonArray* state = json_array_get_array_element(states, iState);
                    auto flight = std::make_shared<OpenskyFlight>();
                    flight->parse(state);
                    flights.emplace_back(std::move(flight));
                }
                notifyAll(flights);
            }
            catch (const JsonException& ex) {
                auto msg = Glib::ustring::sprintf("Unable to parse flight data %s", ex.what());
                notifyAll(msg, 0);
            }
        }
        else {
            std::cout << "OpenskyFlights::notify"
                      << " errror " << error
                      << " status " << status
                      << " no opensky req!" << std::endl;
        }
    }

}


