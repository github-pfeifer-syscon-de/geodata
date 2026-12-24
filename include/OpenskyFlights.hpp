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

#include <json-glib/json-glib.h>


#include "Flights.hpp"

class OpenskyRequest
: public SpoonMessageStream
{
public:
    OpenskyRequest();
    explicit OpenskyRequest(const OpenskyRequest& other) = delete;
    virtual ~OpenskyRequest() = default;

    static constexpr auto REQUEST_HOST{"https://opensky-network.org"};
    static constexpr auto REQUEST_PATH{"api/states/all"};
};

// Ref https://openskynetwork.github.io/opensky-api/rest.html#all-state-vectors
class OpenskyFlight
: public Flight {
public:
    OpenskyFlight();
    explicit OpenskyFlight(const OpenskyFlight& other) = delete;
    virtual ~OpenskyFlight() = default;

    void parse(JsonArray* state);

    enum class IDX_FLD : uint32_t {
    ICAO24          // 0u
    , CALLSIGN      // 1u
    , COUNTRY       // 2u
    , TIME_POS      // 3u
    , CONTACT       // 4u
    , LONGITUDE     // 5u
    , LATITUDE      // 6u
    , BARO_ALTITUDE // 7u
    , ON_GROUND     // 8u
    , VELOCITY      // 9u
    , TRACK         // 10u
    , VERTICAL_RATE // 11u
    , UNKNOWN12     // 12u
    , GEO_ALTITUDE  // 13u
    , SQUAKE        // 14u
    , SPI           // 15u
    , POSITION_SRC  // 16u
    , CATEGORY      // 17u
    };
    static guint FLD_IDX(IDX_FLD idxFld) {
        return static_cast<guint>(idxFld);
    }
protected:
    bool isValue(JsonArray* state, IDX_FLD idx, guint stateLen);
    double getDouble(JsonArray* state, IDX_FLD idx, guint stateLen);
    std::string getString(JsonArray* state, IDX_FLD idx, guint stateLen);
    bool getBoolean(JsonArray* state, IDX_FLD idx, guint stateLen);

};

class OpenskyFlights
: public Flights
{
public:
    OpenskyFlights();
    explicit OpenskyFlights(const OpenskyFlights& other) = delete;
    virtual ~OpenskyFlights() = default;

    void query(GeoBounds& bounds) override;
    std::string getServiceName() override;

    void notify(const Glib::ustring& error, int status, SpoonMessageStream* message);


    static constexpr auto SERVICE_NAME = "Opensky";
};
