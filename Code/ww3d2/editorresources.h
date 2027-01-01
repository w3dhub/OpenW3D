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
#include <d3d9.h>

// Track owning slots, not COM references. A device change prepares every copy
// before replacing any slot; failure leaves the original resources intact.
void Register_Editor_Resource(IDirect3DTexture9 **slot, bool *dirty = nullptr);
void Register_Editor_Resource(IDirect3DVertexBuffer9 **slot);
void Register_Editor_Resource(IDirect3DIndexBuffer9 **slot);
void Unregister_Editor_Resource(void *slot);
bool Migrate_Editor_Resources(IDirect3DDevice9 *device);
#endif
