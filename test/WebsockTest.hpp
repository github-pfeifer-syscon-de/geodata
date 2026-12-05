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



#include <glibmm.h>
#include <giomm.h>
#include <memory>

#include "Spoon.hpp"
#include "GeoEvents.hpp"

class WebsockTest
: public Gio::Application
, public psc::geo::GeoEventListener
{
public:
    WebsockTest();
    explicit WebsockTest(const WebsockTest& other) = delete;
    virtual ~WebsockTest() = default;

    void notifyError(const Glib::ustring& error, int status);
    void notifyGeoEvents(psc::geo::EventType eventType, const std::vector<psc::geo::PtrFeature>& events) override;
    void notifyGeoError(psc::geo::EventType eventType, const std::string& error) override;

    void on_activate() override;
    int getResult();
protected:
    static void callback(GObject *source, GAsyncResult *result, gpointer user_data);

    void start();
private:
    Glib::ustring m_error;
    int m_status{};
    std::shared_ptr<SpoonSession> m_spoonSess;
    std::shared_ptr<SpoonWebSocketStream> m_spoonStrm;
    sigc::connection m_timer;
     std::shared_ptr<psc::geo::GeoEventsConfig> m_geoEventsConfig;
};
