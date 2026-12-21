/* -*- Mode: c++; c-basic-offset: 4; tab-width: 4; coding: utf-8; -*-  */
/*
 * Copyright (C) 2023 RPf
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
#include <sstream>      // std::ostringstream
#include <iostream>
#include <iomanip>
#include <JsonHelper.hpp>
#include <psc_format.hpp>
#include <StringUtils.hpp>

#include "Weather.hpp"

WebMapServiceConf::WebMapServiceConf(const Glib::ustring& name, const Glib::ustring& address, int delay_sec, const Glib::ustring& type, bool viewCurrentTime)
: m_name{name}
, m_address{address}
, m_delay_sec{delay_sec}
, m_type{type}
, m_viewCurrentTime{viewCurrentTime}
{
}

WeatherImageRequest::WeatherImageRequest(const Glib::ustring& host, const Glib::ustring& path)
: SpoonMessageStream(host, path)
{
}


Glib::RefPtr<Gdk::Pixbuf>
WeatherImageRequest::get_pixbuf()
{
    GInputStream *stream = get_stream();
    psc::log::Log::logAdd(psc::log::Level::Debug, [&] {
        return psc::fmt::format("pixbuf stream {}", static_cast<void*>(stream));
    });
    if (stream != nullptr) {
        gssize pos{};
        try {
            Glib::RefPtr<Gdk::PixbufLoader> loader = Gdk::PixbufLoader::create();
            GError *error = nullptr;
            std::array<unsigned char, READ_BUF_SIZE> buf;
            while (true) {
                gssize len = g_input_stream_read(stream, buf.data(), buf.size(), nullptr, &error);
                if (len <= 0) {
                    break;
                }
                if (error) {
                    psc::log::Log::logAdd(psc::log::Level::Error, [&] {
                        return psc::fmt::format("Error reading http {}", error->message);
                    });
                    g_error_free(error);
                    break;
                }
                loader->write(buf.data(), static_cast<unsigned long>(len));
                pos += len;
            }
            psc::log::Log::logAdd(psc::log::Level::Debug, [&] {
                return psc::fmt::format("pixbuf close {}", static_cast<void*>(stream));
            });
            if (!g_input_stream_is_closed(stream)) {
                g_input_stream_close(stream, nullptr, nullptr);
            }
            loader->close();
            return loader->get_pixbuf();
        }
        catch (const Glib::Error& ex) {    // Gdk::PixbufError
            psc::log::Log::logAdd(psc::log::Level::Error, [&] {
                return psc::fmt::format("Error {} reading image pixmap at {}", ex, pos);
            });
        }
    }
    else {
        psc::log::Log::logAdd(psc::log::Level::Error, "WeatherRequest::get_pixbuf no data ");
    }
    return Glib::RefPtr<Gdk::Pixbuf>();
}

ImageAsyncReader::ImageAsyncReader(GInputStream* inputStream)
: m_stream{Glib::wrap(inputStream, true)}   // we reference (copy is not what it does) the stream as we don't want to change the request handling
, m_loader{Gdk::PixbufLoader::create()}
, m_buf{std::make_unique<BUF_TYPE>()}
, m_readCancelable{Gio::Cancellable::create()}
{
    //std::cout << "WeatherImageAsyncReader::WeatherImageAsyncReader " << static_cast<void*>(this) << std::endl;
}

ImageAsyncReader::~ImageAsyncReader()
{
    if (!m_stream->is_closed()) {
        m_stream->close();
    }
    //std::cout << "WeatherImageAsyncReader::~WeatherImageAsyncReader " << static_cast<void*>(this) << std::endl;
}

ImageAsyncReader::type_signal_image
ImageAsyncReader::signal_image()
{
    return m_signal_image;
}

void
ImageAsyncReader::asyncCallback(const Glib::RefPtr<Gio::AsyncResult>& result)
{
    try {
        const auto len = m_stream->read_finish(result);
        if (len <= 0) {
            m_stream->close();
            notify_completed();
            return;
        }
        try {
            //std::cout << "WeatherImageAsyncReader::instance_write_part got " << len << std::endl;
            m_loader->write(m_buf->data(), static_cast<gsize>(len));
            readNext();     // continue reading
            m_pos += len;
        }
        catch (const Glib::Error& ex) {    // Gdk::PixbufError
            psc::log::Log::logAdd(psc::log::Level::Error, [&] {
                return psc::fmt::format("Error write image pixmap {} at {}" , ex, m_pos);
            });
            notify_error("Write to pixbuf " + ex.what());
        }
    }
    catch (const std::exception& exc) {
        psc::log::Log::logAdd(psc::log::Level::Error, [&] {
            return psc::fmt::format("Error read stream {} at {}", exc, m_pos);
        });
        notify_error("Read stream " + std::string(exc.what()));
    }
}


void
ImageAsyncReader::notify_error(const std::string& error)
{
    Glib::RefPtr<Gdk::Pixbuf> pixbuf;
    m_signal_image.emit(error, pixbuf);
}

void
ImageAsyncReader::notify_completed()
{
    m_loader->close();
    auto pixbuf = m_loader->get_pixbuf();
    //std::cout << "WeatherImageAsyncReader::instance_notify_completed "
    //          << static_cast<void*>(this)
    //          << " pixbuf " << static_cast<void*>(pixbuf.get())
    //          << " pos " << m_pos << std::endl;
    m_signal_image.emit("", pixbuf);
}

void
ImageAsyncReader::readNext()
{
    m_stream->read_async(
        m_buf->data(), m_buf->size()
        , sigc::mem_fun(*this, &ImageAsyncReader::asyncCallback)
        , m_readCancelable);
}

void
ImageAsyncReader::requestPixbuf()
{
    psc::log::Log::logAdd(psc::log::Level::Debug, [&] {
        return psc::fmt::format("WeatherImageAsyncReader::request_pixbuf {}", static_cast<void*>(this));
    });
    if (m_stream) {
        readNext();
    }
    else {
        psc::log::Log::logAdd(psc::log::Level::Error, "WeatherImageAsyncReader::request_pixbuf no stream");
    }
}

ImageAsyncReaderRegistry::ImageAsyncReaderRegistry()
{
    m_requests.reserve(16);
}

void
ImageAsyncReaderRegistry::move_reader(PtrImageAsyncReader& asyncReader)
{
    m_requests.emplace_back(std::move(asyncReader));
}

void
ImageAsyncReaderRegistry::remove_reader(ImageAsyncReader* reader)
{
    auto toRemove = std::ranges::remove_if(m_requests, [&](const PtrImageAsyncReader& ptrReader)->bool {
        return ptrReader.get() == reader;
    });
    if (std::distance(toRemove.begin(), toRemove.end()) == 0) {
        std::cout << "WebMapTest::remove_reader remove none found!" << std::endl;
    }
    m_requests.erase(toRemove.begin(), toRemove.end());
}


Glib::ustring
WeatherProduct::get_id()
{
    return m_id;
}

Glib::ustring
WeatherProduct::get_name()
{
    return m_name;
}

WeatherProduct::type_signal_legend
WeatherProduct::signal_legend()
{
    return m_signal_legend;
}

Weather::Weather(WeatherConsumer* consumer)
: m_consumer{consumer}
{
}

WeatherConsumer*
Weather::get_consumer()
{
    return m_consumer;
}

void Weather::logMsg(
      psc::log::Level level
    , const Glib::ustring& msg
    , std::source_location source)
{
    if (m_log) {
        m_log->log(level, msg, source);
    }
    else {
        std::cout << source << msg << std::endl;
    }
}

void
Weather::inst_on_image_callback(const Glib::ustring& error, int status, SpoonMessageStream* message)
{
    if (!error.empty() || status != SpoonMessage::OK) {
        logMsg(psc::log::Level::Warn,Glib::ustring::sprintf("Error image error %s response %d %s", error, status, SpoonMessage::decodeStatus(status)));
        auto* weatherError = dynamic_cast<WeatherConsumerError*>(m_consumer);
        if (weatherError != nullptr) {
            weatherError->weather_image_error(error, status);
        }
        return;
    }
    auto stream = message->get_stream();
    if (!stream) {
        logMsg(psc::log::Level::Warn, "Error image no data");
        return;
    }
    auto request = dynamic_cast<WeatherImageRequest*>(message);
    if (request) {
        if (m_consumer != nullptr) {
            m_consumer->weather_image_notify(*request);
        }
    }
    else {
        logMsg(psc::log::Level::Warn, "Could not reconstruct weather request");
    }
}

void
Weather::inst_on_legend_callback(const Glib::ustring& error, int status, SpoonMessageDirect* message, std::shared_ptr<WeatherProduct> product)
{
   if (!error.empty()) {
        logMsg(psc::log::Level::Warn, Glib::ustring::sprintf("error legend %s", error));
        return;
    }
    if (status != SpoonMessage::OK) {
        logMsg(psc::log::Level::Warn, Glib::ustring::sprintf("Error legend response %d %s", status, SpoonMessage::decodeStatus(status)));
        return;
    }
    auto data = message->get_bytes();
    if (!data) {
        logMsg(psc::log::Level::Warn, "Error legend no data");
        return;
    }
    try {
        Glib::RefPtr<Gdk::PixbufLoader> loader = Gdk::PixbufLoader::create();
        loader->write(data->get_data(), data->size());
        loader->close();
        if (loader->get_pixbuf()) {
            auto pixbuf = loader->get_pixbuf();
            logMsg(psc::log::Level::Debug, Glib::ustring::sprintf("Loading legend pixbuf chan %d width %d height %d", pixbuf->get_n_channels(), pixbuf->get_width(), pixbuf->get_height()));
            if (product) {
                product->set_legend(pixbuf);
            }
        }
        else {
            logMsg(psc::log::Level::Warn, "Error loading legend empty pixbuf");
        }
    }
    catch (const Glib::Error& ex) {
        logMsg(psc::log::Level::Warn, Glib::ustring::sprintf("Error reading legend pixmap %s",  ex.what()));
    }
}

void
Weather::requestImage(const std::shared_ptr<WeatherImageRequest>& request)
{
    getSpoonSession()->send(request);
}


void
Weather::add_product(std::shared_ptr<WeatherProduct> product)
{
    const Glib::ustring& productId = product->get_id();
    auto entry = std::pair<Glib::ustring, std::shared_ptr<WeatherProduct>>(productId, product);
    m_products.insert(entry);
}

std::shared_ptr<WeatherProduct>
Weather::find_product(const Glib::ustring& productId)
{
    auto entry = m_products.find(productId);
    if (entry != m_products.end()) {
        return (*entry).second;
    }
    return std::shared_ptr<WeatherProduct>();
}

std::vector<std::shared_ptr<WeatherProduct>>
Weather::get_products()
{
    std::vector<std::shared_ptr<WeatherProduct>> weatherProducts;
    weatherProducts.reserve(m_products.size());
    for (auto& prod : m_products) {
        weatherProducts.push_back(prod.second);
    }
    return weatherProducts;
}

std::shared_ptr<SpoonSession>
Weather::getSpoonSession()
{
    if (!spoonSession) {
        spoonSession = std::make_shared<SpoonSession>("map private use ");// last ws will add libsoup3
    }
    return spoonSession;
}

Weather::type_signal_products_completed
Weather::signal_products_completed()
{
    return m_signal_products_completed;
}

void
Weather::setLog(const std::shared_ptr<psc::log::Log>& log)
{
    m_log = log;
}