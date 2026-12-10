/*
** Command & Conquer Renegade(tm)
** Copyright 2026 OpenW3D Contributors.
**
** This program is free software: you can redistribute it and/or modify
** it under the terms of the GNU General Public License as published by
** the Free Software Foundation, either version 3 of the License, or
** (at your option) any later version.
**
** This program is distributed in the hope that it will be useful,
** but WITHOUT ANY WARRANTY; without even the implied warranty of
** MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
** GNU General Public License for more details.
**
** You should have received a copy of the GNU General Public License
** along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

#pragma once

#ifdef PARAM_EDITING_ON
// Call on the rendering thread between frames. Rejected leaves the previous
// device usable. DeviceUnavailable means rendering must wait for recovery.
enum class EditorRenderModeResult
{
    Applied,
    Rejected,
    DeviceUnavailable
};

// Resize or change fullscreen state while retaining the device and its managed
// resources. The caller controls window styles and must prevent render re-entry.
EditorRenderModeResult Set_Editor_Render_Mode(int width, int height, int bits, bool windowed);

// Switch a live windowed editor to another adapter, retaining scene resources.
// A failed preparation leaves the old device active. Leave fullscreen first.
EditorRenderModeResult Set_Editor_Render_Device(int device);
#endif
