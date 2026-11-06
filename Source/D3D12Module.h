#pragma once
#include "Module.h"
#include <wrl/client.h>
#include <dxgi1_6.h>

using Microsoft::WRL::ComPtr;

class D3D12Module : public Module
{
public:
    bool init() override;
    bool cleanUp() override;

private :
	// Add any private members or methods specific to the D3D12Module here
    ComPtr<IDXGIFactory6> factory;
	ComPtr<IDXGIAdapter4> adapter;
    ComPtr<ID3D12Device5> device;
};

