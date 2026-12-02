/* Copyright 2026 OpenW3D contributors; SPDX-License-Identifier: GPL-3.0-or-later */
#pragma once

#ifdef PARAM_EDITING_ON
// Call on the rendering thread between frames. Rejected leaves the previous
// device usable. DeviceUnavailable means rendering must wait for recovery.
enum class EditorRenderModeResult { Applied, Rejected, DeviceUnavailable };

// Resize or change fullscreen state while retaining the device and its managed
// resources. The caller controls window styles and must prevent render re-entry.
EditorRenderModeResult Set_Editor_Render_Mode(int width, int height, int bits, bool windowed);

// Switch a live windowed editor to another adapter, retaining scene resources.
// A failed preparation leaves the old device active. Leave fullscreen first.
EditorRenderModeResult Set_Editor_Render_Device(int device);
#endif
