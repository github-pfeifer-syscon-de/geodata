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

#include <chrono>
#include <glibmm.h>

class Updateable
{
public:
    Updateable();
    explicit Updateable(const Updateable& other) = delete;
    virtual ~Updateable() = default;

    static std::chrono::seconds asDuration(Glib::TimeSpan& timeSpan);
    void setLastQuery();
    Glib::DateTime getLastQuery();
    bool isUpdate();
    std::chrono::seconds getUpdateInterval();
    template<typename Rep, typename Period>
    void setUpdateInterval(std::chrono::duration<Rep, Period> interval) {
        m_updateInterval = std::chrono::duration_cast<std::chrono::seconds>(interval);
    }

protected:
    Glib::DateTime m_lastQuery;
    std::chrono::seconds m_updateInterval{60};

};
