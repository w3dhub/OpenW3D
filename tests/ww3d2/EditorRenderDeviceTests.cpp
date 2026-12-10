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

#include "assetmgr.h"
#include "dx8wrapper.h"
#include "editorrendermode.h"
#include "rddesc.h"
#include "ww3d.h"

#include <cstdio>
#include <cstring>
#include <memory>
#include <type_traits>

namespace
{
using Result = EditorRenderModeResult;

struct TestFailure
{
};

void Check(bool passed, const char *expression, int line)
{
    if (!passed) {
        std::fprintf(stderr, "line %d: %s\n", line, expression);
        throw TestFailure{};
    }
}

#define CHECK(expression) Check((expression), #expression, __LINE__)

struct ReleaseRef
{
    void operator()(RefCountClass *object) const
    {
        object->Release_Ref();
    }
};

template <typename T>
using Ref = std::unique_ptr<T, ReleaseRef>;

bool Has_Windowed_Device(HWND window)
{
    auto *d3d = Direct3DCreate9(D3D_SDK_VERSION);
    if (!d3d) {
        return false;
    }
    if (d3d->GetAdapterCount() == 0) {
        d3d->Release();
        return false;
    }

    IDirect3DDevice9 *device = nullptr;
    D3DPRESENT_PARAMETERS params{};
    params.Windowed = TRUE;
    params.hDeviceWindow = window;
    params.BackBufferWidth = 192;
    params.BackBufferHeight = 144;
    params.SwapEffect = D3DSWAPEFFECT_DISCARD;
    const HRESULT hr = d3d->CreateDevice(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, window,
                                         D3DCREATE_SOFTWARE_VERTEXPROCESSING, &params, &device);
    d3d->Release();
    if (hr == D3DERR_NOTAVAILABLE) {
        return false;
    }
    CHECK(SUCCEEDED(hr));
    device->Release();
    return true;
}

void Check_Backbuffer(UINT width, UINT height)
{
    int reportedWidth, reportedHeight, bits;
    bool windowed;
    WW3D::Get_Device_Resolution(reportedWidth, reportedHeight, bits, windowed);
    CHECK(windowed && reportedWidth == static_cast<int>(width) && reportedHeight == static_cast<int>(height));

    auto *device = DX8Wrapper::_Get_D3D_Device8();
    IDirect3DSurface9 *backbuffer = nullptr;
    CHECK(SUCCEEDED(device->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &backbuffer)));
    D3DSURFACE_DESC desc{};
    const HRESULT hr = backbuffer->GetDesc(&desc);
    backbuffer->Release();
    CHECK(SUCCEEDED(hr) && desc.Width == width && desc.Height == height);
    CHECK(SUCCEEDED(device->Clear(0, nullptr, D3DCLEAR_TARGET, 0xff346789, 1.0f, 0)));
}

void Test_Reset()
{
    auto *device = DX8Wrapper::_Get_D3D_Device8();
    WW3D::Set_Ext_Swap_Interval(0);
    CHECK(Set_Editor_Render_Mode(0, 144, 32, true) == Result::Rejected);
    CHECK(Set_Editor_Render_Device(-1) == Result::Rejected);
    CHECK(Set_Editor_Render_Device(WW3D::Get_Render_Device_Count()) == Result::Rejected);
    Check_Backbuffer(192, 144);

    Ref<TextureClass> target(new TextureClass(4, 4, WW3D_FORMAT_A8R8G8B8, TextureClass::MIP_LEVELS_1,
                                              TextureClass::POOL_DEFAULT, true));
    target->Clean();
    DX8Wrapper::Set_DX8_Texture(0, target->Peek_DX8_Texture());
    CHECK(Set_Editor_Render_Mode(224, 160, 32, true) == Result::Applied);
    CHECK(target->Is_Dirty() && target->Peek_DX8_Texture() != nullptr);
    Check_Backbuffer(224, 160);

    // A reference to the implicit backbuffer prevents both Reset and rollback.
    IDirect3DSurface9 *held = nullptr;
    CHECK(SUCCEEDED(device->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &held)));
    const auto failed = Set_Editor_Render_Mode(256, 192, 32, true);
    held->Release();
    CHECK(failed == Result::DeviceUnavailable);
    CHECK(Set_Editor_Render_Mode(0, 192, 32, true) == Result::DeviceUnavailable);
    CHECK(Set_Editor_Render_Device(0) == Result::DeviceUnavailable);

    CHECK(Set_Editor_Render_Mode(256, 192, 32, true) == Result::Applied);
    CHECK(DX8Wrapper::_Get_D3D_Device8() == device);
    Check_Backbuffer(256, 192);
}

void Check_Owner(IDirect3DResource9 *resource)
{
    IDirect3DDevice9 *owner = nullptr;
    CHECK(SUCCEEDED(resource->GetDevice(&owner)));
    const bool matches = owner == DX8Wrapper::_Get_D3D_Device8();
    owner->Release();
    CHECK(matches);
}

enum class Access
{
    Write,
    Verify
};

void Texture_Pixels(IDirect3DTexture9 *texture, Access access)
{
    CHECK(texture->GetLevelCount() == 4);
    for (UINT level = 0; level < 4; ++level) {
        const UINT size = 8U >> level;
        D3DSURFACE_DESC desc{};
        CHECK(SUCCEEDED(texture->GetLevelDesc(level, &desc)) && desc.Width == size && desc.Height == size);

        D3DLOCKED_RECT rect{};
        CHECK(SUCCEEDED(texture->LockRect(level, &rect, nullptr,
                                          access == Access::Verify ? D3DLOCK_READONLY : 0)));

        bool matches = true;
        for (UINT y = 0; y < size; ++y) {
            auto *row = reinterpret_cast<DWORD *>(static_cast<char *>(rect.pBits) + y * rect.Pitch);
            for (UINT x = 0; x < size; ++x) {
                const DWORD expected = 0xff000000 | (level << 16) | (y << 8) | x;
                if (access == Access::Write) {
                    row[x] = expected;
                } else if (row[x] != expected) {
                    matches = false;
                }
            }
        }
        CHECK(SUCCEEDED(texture->UnlockRect(level)));
        CHECK(matches);
    }
}

template <typename Buffer, typename T, size_t N>
void Buffer_Contents(Buffer *buffer, const T (&expected)[N], Access access)
{
    void *data = nullptr;
    CHECK(SUCCEEDED(buffer->Lock(0, sizeof(expected), &data, access == Access::Verify ? D3DLOCK_READONLY : 0)));
    if (access == Access::Write) {
        std::memcpy(data, expected, sizeof(expected));
    }
    const bool matches = std::memcmp(data, expected, sizeof(expected)) == 0;
    CHECK(SUCCEEDED(buffer->Unlock()));
    CHECK(matches);
}

void Test_Migration()
{
    Ref<TextureClass> texture(new TextureClass(8, 8, WW3D_FORMAT_A8R8G8B8, TextureClass::MIP_LEVELS_ALL));
    auto *original = texture->Peek_DX8_Texture();
    CHECK(original != nullptr);
    Ref<TextureClass> alias(new TextureClass(original));
    Ref<TextureClass> target(new TextureClass(4, 4, WW3D_FORMAT_A8R8G8B8, TextureClass::MIP_LEVELS_1,
                                              TextureClass::POOL_DEFAULT, true));
    target->Clean();

    Ref<DX8VertexBufferClass> vb(new DX8VertexBufferClass(D3DFVF_XYZ, 3));
    Ref<DX8IndexBufferClass> ib(new DX8IndexBufferClass(3));
    const float vertices[] = {1, 2, 3, 4, 5, 6, 7, 8, 9};
    const WORD indices[] = {2, 0, 1};

    Texture_Pixels(original, Access::Write);
    Buffer_Contents(vb->Get_DX8_Vertex_Buffer(), vertices, Access::Write);
    Buffer_Contents(ib->Get_DX8_Index_Buffer(), indices, Access::Write);

    // Register the locked texture last to force a failure after copies have been prepared.
    Ref<TextureClass> blocked(new TextureClass(4, 4, WW3D_FORMAT_A8R8G8B8, TextureClass::MIP_LEVELS_1));
    auto *locked = blocked->Peek_DX8_Texture();
    CHECK(locked != nullptr);
    D3DLOCKED_RECT rect{};
    CHECK(SUCCEEDED(locked->LockRect(0, &rect, nullptr, 0)));
    locked->AddRef();

    auto *previous = DX8Wrapper::_Get_D3D_Device8();
    DX8Wrapper::Set_DX8_Texture(0, original);
    const auto failed = Set_Editor_Render_Device(0);
    const HRESULT unlocked = locked->UnlockRect(0);
    locked->Release();

    CHECK(SUCCEEDED(unlocked) && failed == Result::Rejected);
    CHECK(DX8Wrapper::_Get_D3D_Device8() == previous);
    IDirect3DBaseTexture9 *bound = nullptr;
    CHECK(SUCCEEDED(previous->GetTexture(0, &bound)));
    const bool stillBound = bound == original;
    if (bound) {
        bound->Release();
    }
    CHECK(stillBound);
    CHECK(texture->Peek_DX8_Texture() == original && alias->Peek_DX8_Texture() == original);
    CHECK(!target->Is_Dirty());

    auto verify = [&] {
        CHECK(alias->Peek_DX8_Texture() == texture->Peek_DX8_Texture());
        Check_Owner(alias->Peek_DX8_Texture());
        CHECK(target->Peek_DX8_Texture() != nullptr);
        Check_Owner(target->Peek_DX8_Texture());
        Check_Owner(vb->Get_DX8_Vertex_Buffer());
        Check_Owner(ib->Get_DX8_Index_Buffer());
        Texture_Pixels(alias->Peek_DX8_Texture(), Access::Verify);
        Buffer_Contents(vb->Get_DX8_Vertex_Buffer(), vertices, Access::Verify);
        Buffer_Contents(ib->Get_DX8_Index_Buffer(), indices, Access::Verify);
        Check_Backbuffer(256, 192);
    };
    verify();

    // Adapter zero retries on the same adapter even on a single-GPU host.
    const int adapters = WW3D::Get_Render_Device_Count();
    CHECK(adapters > 0);
    for (int adapter = 0; adapter < adapters; ++adapter) {
        previous = DX8Wrapper::_Get_D3D_Device8();
        target->Clean();
        CHECK(Set_Editor_Render_Device(adapter) == Result::Applied);

        auto *current = DX8Wrapper::_Get_D3D_Device8();
        CHECK(current != previous && WW3D::Get_Render_Device() == adapter);
        CHECK(static_cast<UINT>(WW3D::Get_Ext_Swap_Interval()) == D3DPRESENT_INTERVAL_IMMEDIATE);
        D3DDEVICE_CREATION_PARAMETERS creation{};
        CHECK(SUCCEEDED(current->GetCreationParameters(&creation)));
        CHECK(creation.AdapterOrdinal == WW3D::Get_Render_Device_Desc(adapter).Get_Caps().AdapterOrdinal);
        CHECK(target->Is_Dirty());
        verify();
    }
    std::printf("Verified device replacement across %d enumerated adapter(s)\n", adapters);
}

int Test_Live()
{
    using Window = std::unique_ptr<std::remove_pointer_t<HWND>, decltype(&DestroyWindow)>;
    Window host(CreateWindowExW(WS_EX_NOACTIVATE, L"STATIC", L"ww3d2 editor test", WS_OVERLAPPEDWINDOW, 0, 0, 320,
                                240, nullptr, nullptr, GetModuleHandleW(nullptr), nullptr),
                DestroyWindow);
    CHECK(host != nullptr);
    // The legacy initializer shows top-level windows. A child of a hidden host stays hidden.
    Window window(CreateWindowExW(0, L"STATIC", L"", WS_CHILD, 0, 0, 320, 240, host.get(), nullptr,
                                  GetModuleHandleW(nullptr), nullptr),
                  DestroyWindow);
    CHECK(window != nullptr);
    if (!Has_Windowed_Device(host.get())) {
        std::fprintf(stderr, "Skipping live tests: no windowed Direct3D 9 HAL device is available.\n");
        return 77;
    }

    WW3DAssetManager assets;
    CHECK(WW3D::Init(window.get()) == WW3D_ERROR_OK);
    struct Shutdown
    {
        ~Shutdown()
        {
            WW3D::Shutdown();
        }
    } shutdown;
    CHECK(WW3D::Get_Render_Device_Count() > 0);
    CHECK(WW3D::Set_Render_Device(0, 192, 144, 32, 1, false) == WW3D_ERROR_OK);
    CHECK(!IsWindowVisible(window.get()));

    Test_Reset();
    Test_Migration();
    return 0;
}
}

int main(int argc, char **argv)
{
    try {
        if (argc == 2 && std::strcmp(argv[1], "--uninitialized") == 0) {
            CHECK(Set_Editor_Render_Mode(192, 144, 32, true) == Result::DeviceUnavailable);
            CHECK(Set_Editor_Render_Device(0) == Result::DeviceUnavailable);
            return 0;
        }
        if (argc == 2 && std::strcmp(argv[1], "--live") == 0) {
            return Test_Live();
        }
        std::fprintf(stderr, "Expected --uninitialized or --live\n");
    } catch (const TestFailure &) {
        return 1;
    }
    return 1;
}
