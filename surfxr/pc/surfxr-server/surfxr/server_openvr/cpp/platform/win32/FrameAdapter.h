#pragma once
#include <d3d11.h>
#include <wrl/client.h>

namespace frame_worker {
enum class Backend { Unknown, Nvenc, Amf, Vpl };
inline Backend backend(ID3D11Device* device) {
    Microsoft::WRL::ComPtr<IDXGIDevice> dxgi;
    Microsoft::WRL::ComPtr<IDXGIAdapter> adapter;
    DXGI_ADAPTER_DESC desc{};
    if (!device || FAILED(device->QueryInterface(IID_PPV_ARGS(&dxgi)))
        || FAILED(dxgi->GetAdapter(&adapter)) || FAILED(adapter->GetDesc(&desc)))
        return Backend::Unknown;
    switch (desc.VendorId) {
    case 0x10de: return Backend::Nvenc;
    case 0x1002: return Backend::Amf;
    case 0x8086: return Backend::Vpl;
    default: return Backend::Unknown;
    }
}
}
