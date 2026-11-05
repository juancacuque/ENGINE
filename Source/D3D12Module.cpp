#include "Globals.h"
#include "D3D12Module.h"

bool D3D12Module::init()
{
#if defined(_DEBUG)
    ComPtr<ID3D12Debug> debugController;
    if (SUCCEEDED(D3D12GetDebugInterface(IID_PPV_ARGS(&debugController))))
    {
        debugController->EnableDebugLayer();
    }
#endif

    UINT flags = 0;
#if defined(_DEBUG)
    flags |= DXGI_CREATE_FACTORY_DEBUG; //only debug
#endif
    EnumAdapterByGpuPreference
    if (FAILED(CreateDXGIFactory2(flags, IID_PPV_ARGS(&factory))))
    {
        return false;
    }

    return true;
}

bool D3D12Module::cleanUp()
{
    return true;
}