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

#include <memory>

#include "WebMapService.hpp"



class WebMapTest
: public Gtk::Application   // since we expect gdk to be usable Gio::Appl isn't enough
, public WeatherConsumerError
{
public:
    WebMapTest();
    explicit WebMapTest(const WebMapTest& other) = delete;
    virtual ~WebMapTest() = default;

    void on_activate() override;
    int getResult();

    void weather_image_notify(WeatherImageRequest& request) override;
    void weather_image_error(const Glib::ustring& error, int status) override;
    int get_weather_image_size() {
        return 1024;
    }


protected:
    void start();

private:
    Glib::ustring m_error;
    int m_status{};
    sigc::connection m_timer;
    std::shared_ptr<Weather> m_service;
    std::unique_ptr<ImageAsyncReaderRegistry> m_readerRegistry;
};
