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
#include "Updateable.hpp"

Updateable::Updateable()
{
}


std::chrono::seconds
Updateable::asDuration(Glib::TimeSpan& timeSpan)
{
    auto us = std::chrono::duration<gint64, std::micro>(timeSpan);
    return std::chrono::duration_cast<std::chrono::seconds>(us);
}

void
Updateable::setLastQuery()
{
    m_lastQuery = Glib::DateTime::create_now_local();
}

Glib::DateTime
Updateable::getLastQuery()
{
    return m_lastQuery;
}

bool
Updateable::isUpdate()
{
    auto dt = getLastQuery();
    if (!dt) {
        return true;
    }
    auto now = Glib::DateTime::create_now_local();
    auto diff = now.difference(dt);
    auto dur = asDuration(diff);
    return dur >= getUpdateInterval();
}

std::chrono::seconds
Updateable::getUpdateInterval()
{
    return m_updateInterval;
}