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
#include "WebsockTest.hpp"

#include <iostream>

#include "GeoCoordinate.hpp"

#include "WebsockTest.hpp"

// for now leave this notification as an option
WebsockTest::WebsockTest()
: Gio::Application("de.pfeifer_syscon.websockTest")
{
}


void
WebsockTest::start()
{
    m_spoonSess = std::make_shared<SpoonSession>("Shoe");
    std::cout << "Spoon created session" << std::endl;
    auto geoEventsServices = psc::geo::GeoEventsConfig::getServiceIds();
    std::ranges::for_each(geoEventsServices, [&] (const std::string& id) {
       std::cout << "Available id " << id << std::endl;
    });
    m_geoEventsConfig = psc::geo::GeoEventsConfig::createService(geoEventsServices[0]);
    // need timer for session to get ready
    m_timer = Glib::signal_timeout().connect_seconds([&] {
        if (!m_spoonStrm) {
            auto spoonmsg = std::make_shared<SpoonMessageWebSocket>("wss://www.seismicportal.eu/", "standing_order/websocket");
            spoonmsg->signal_receive().connect([&] (const Glib::ustring& error, int status, const std::shared_ptr<SpoonWebSocketStream>& strm) {
                std::cout << "Signal received from spoon"
                          << " error " << error
                          << " status " << status
                          << " strm " << static_cast<void*>(strm.get()) << std::endl;
                m_error = error;
                m_status = status;
                m_spoonStrm = strm;
                if (m_spoonStrm) {
                    m_spoonStrm->setKeepAliveIntervalSeconds(30);
                    m_spoonStrm->signal_receive_data().connect( [&] (gint type, const Glib::RefPtr<Glib::ByteArray>& data) {
                        std::cout << "signal_receive_data type " << type << std::endl;
                        if (data) {
                            auto cdata = reinterpret_cast<const char*>(data->get_data());
                            std::string sdata{cdata, data->size()};
                            std::cout << "    data\n" << sdata << std::endl;
                        }
                    });
                }
            });
            m_spoonSess->send(spoonmsg);
        }
        if (m_geoEventsConfig) {
            m_geoEventsConfig->signal_events_notification().connect(
                sigc::mem_fun(*this, &WebsockTest::notifyGeoEvents));
            m_geoEventsConfig->getEvents();
        }
        return false;
    }, 5);
}

void
WebsockTest::notifyGeoEvents(psc::geo::EventType eventType, const std::string& error, const std::vector<psc::geo::PtrFeature>& events)
{
    if (!error.empty()) {
        std::cout << "WebsockTest::notifyGeoEvents"
             << " error " << error << std::endl;
        notifyError(error, 0);
    }
    else {

        std::cout << "WebsockTest::notifyGeoEvents got " << events.size() << std::endl;
        for (const auto& event : events) {
            auto prop = event->getProperties();
            std::cout << "id: " << m_geoEventsConfig->getId(prop) << std::endl;
            auto geom = event->getGeometry();
            auto pnt = std::dynamic_pointer_cast<psc::geo::Point>(geom);
            if (pnt) {
                auto coord = pnt->getCoordinate();
                std::cout << "   point lon " << coord.getLongitude()
                          << " lat " << coord.getLatitude() << std::endl;
            }
            else {
                std::cout << "   There is no point..." << std::endl;
            }
            if (true) {
                std::cout << "Info " << m_geoEventsConfig->getInfo(prop) << std::endl;
            }
            else {
                auto keys = prop->getKeys();
                for (const auto& entry : keys) {
                    auto key = entry.first;
                    auto type = entry.second;
                    switch (type) {
                    case psc::geo::ValueType::Boolean:
                        std::cout << "   bool " << key << "=" << std::boolalpha << prop->getBool(key) << std::endl;
                        break;
                    case psc::geo::ValueType::Integer:
                        std::cout << "   int " << key << "="  << prop->getInteger(key) << std::endl;
                        break;
                    case psc::geo::ValueType::Double:
                        std::cout << "   double " << key << "="  << prop->getDouble(key) << std::endl;
                        break;
                    case psc::geo::ValueType::String:
                        std::cout << "   string " << key << "="  << prop->getString(key) << std::endl;
                        break;
                    default:
                        std::cout << "Unknown type " << static_cast<int>(type) << std::endl;
                        break;
                    }
                }
            }
        }
    }
}

void
WebsockTest::notifyError(const Glib::ustring& error, int status)
{
    std::cout << "WebsockTest::notifyError"
              << " error " << error
              << " status " << status << std::endl;
    m_error = error;
    m_status = status;
    if (m_timer.connected()) {
        m_timer.disconnect();
    }
}


void
WebsockTest::on_activate()
{
    // create main loop so the dispatch works
    auto main = Glib::MainLoop::create(false);
    main->get_context()->signal_idle().connect_once(
            sigc::mem_fun(*this, &WebsockTest::start));
    main->get_context()->signal_timeout().connect_seconds_once([&] {
        if (m_timer.connected()) {
            m_timer.disconnect();
        }
        m_spoonStrm.reset();
        m_spoonSess.reset();
        main->quit();
    }, 5*60);      // as it takes time to see messages arrive (for history see GeoEvent e.g. Emsc)
    main->run();
}

int
WebsockTest::getResult()
{
    if (!m_error.empty() || m_status != 101) {  // redirected is the expected status
        return 1;
    }
    return 0;
}


int main(int argc, char** argv)
{
    std::setlocale(LC_ALL, "");      // make locale dependent, and make glib accept u8 const !!!
    Glib::init();
    Gio::init();

    WebsockTest app;
    app.run(argc, argv);
    return app.getResult();
}