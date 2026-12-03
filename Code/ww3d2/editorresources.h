/* Copyright 2026 OpenW3D contributors; SPDX-License-Identifier: GPL-3.0-or-later */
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
