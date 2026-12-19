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

#include <algorithm>

#include "WebMapTest.hpp"
#include "WeatherConfig.hpp"


WebMapTest::WebMapTest()
: Gtk::Application("de.pfeifer_syscon.webmapTest")
, m_readerRegistry{std::make_unique<ImageAsyncReaderRegistry>()}
{
}


void
WebMapTest::start()
{
    // this is by intention as service we do not understand
    //  - to find the reason
    //  - improve error handling
    //auto serviceConf = std::make_shared<WebMapServiceConf>("Smithsonian"
    //    ,"https://webservices.volcano.si.edu/geoserver/wfs"
    //    ,1800
    //    ,"WMS"
    //    ,false);
    auto serviceConf = std::make_shared<WebMapServiceConf>("Smithsonian"
        ,"https://view.eumetsat.int/geoserver/wms"
        ,1800
        ,"WMS"
        ,false);
    m_service = std::make_shared<WebMapService>(this, serviceConf, 600);
    m_timer = Glib::signal_timeout().connect_seconds([&] {
        auto products = m_service->get_products();
        if (products.empty()) {
            std::cout << "Querying products" << std::endl;
            m_service->signal_products_completed().connect([&] {
                m_status = 1;
                std::cout << "WeatherProduct completed" << std::endl;
                auto productsComp = m_service->get_products();
                std::cout << "prod size " << productsComp.size() << std::endl;
                for (auto& prod : productsComp) {
                    auto id = prod->get_id();
                    std::cout << "prod\n"
                              << "   id " << id << "\n"
                              << "   name " << prod->get_name() << std::endl;
                    if (//id.find("E3WebApp_Emissions") != std::string::npos    // smithsonian example
                        id.find("msg_fes:h60b") != std::string::npos) {      // eumetsat
                        m_service->request(id);
                    }
                }});
            m_service->capabilities();
            return true;
        }
        return false;
    }, 1);
}

void
WebMapTest::weather_image_notify(WeatherImageRequest& request)
{
    std::cout << "WebMapTest::weather_image_notify " << m_status << std::endl;
    auto asyncReader = std::make_unique<ImageAsyncReader>(request.get_stream());
    asyncReader->signal_image().connect([this, asyncReaderPtr = asyncReader.get()]  // need use .get here, as within the lambda body the uniqueptr is gone!
        (const std::string& error, const Glib::RefPtr<Gdk::Pixbuf>& pixbuf) {
        if (!error.empty()) {
            std::cout << "Async reader " << static_cast<void*>(asyncReaderPtr)
                      << " error " << error << std::endl;
            m_error = error;
        }
        else {
            std::cout << "Async reader " << static_cast<void*>(asyncReaderPtr)
                      << " pixbuf " << static_cast<void*>(pixbuf.get()) << std::endl;
            if (pixbuf) {
                // use this if needed
                //pixbuf->save(Glib::ustring::sprintf("pixbuf%04d.png", m_status), "png");
                ++m_status;
            }
        }
        auto ctx = Glib::MainContext::get_default();
        auto readerRegistry = m_readerRegistry.get();
        ctx->signal_idle().connect_once(        // delay removal
            sigc::bind(
                    sigc::mem_fun(*readerRegistry, &ImageAsyncReaderRegistry::remove_reader)
                    , asyncReaderPtr));
    });
    asyncReader->requestPixbuf();
    m_readerRegistry->move_reader(asyncReader);
}


void
WebMapTest::weather_image_error(const Glib::ustring& error, int status)
{
    std::cout << "WebMapTest::weather_image_notify"
              << " error " << error
              << " status " << status << std::endl;
}

void
WebMapTest::on_activate()
{
    // create main loop so the dispatch works
    auto main = Glib::MainLoop::create(false);
    main->get_context()->signal_idle().connect_once(
            sigc::mem_fun(*this, &WebMapTest::start));
    main->get_context()->signal_timeout().connect_seconds_once([&] {
        if (m_timer.connected()) {
            m_timer.disconnect();
        }
        main->quit();
    }, 1*60);      // as it takes time to see messages arrive
    main->run();
}

int
WebMapTest::getResult()
{
    if (!m_error.empty() || m_status == 0) {  // redirected the expected status
        return 1;
    }
    return 0;
}


int main(int argc, char** argv)
{
    std::setlocale(LC_ALL, "");      // make locale dependent, and make glib accept u8 const !!!
    Glib::init();
    Gio::init();

    WebMapTest app;
    app.run(argc, argv);
    return app.getResult();
}