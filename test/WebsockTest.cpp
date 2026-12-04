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

// for leave this notification as an option -> ref issue probably gbytes
WebsockTest::WebsockTest()
: Gio::Application("de.pfeifer_syscon.websockTest")
{
}


void
WebsockTest::start()
{
    m_spoonSess = std::make_shared<SpoonSession>("Shoe");
    std::cout << "Spoon created session" << std::endl;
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

        return false;
    }, 5);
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
    if (!m_error.empty() || m_status != 101) {  // redirected os the expected status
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