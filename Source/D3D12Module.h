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
    D3D12Module(HWND hWnd);
private :
	// Add any private members or methods specific to the D3D12Module here
    ComPtr<IDXGIFactory6> factory;
	ComPtr<IDXGIAdapter4> adapter;
    ComPtr<ID3D12Device5> device;
	ComPtr<ID3D12CommandQueue> commandQueue;

    HWND hWnd = NULL;
    unsigned windowWidth = 0;
    unsigned windowHeight = 0;
    static const UINT BUFFER_COUNT = 2;
    ComPtr<IDXGISwapChain4> swapChain;

    ComPtr<ID3D12Resource>       backBuffers[BUFFER_COUNT];
    ComPtr<ID3D12DescriptorHeap> rtvHeap;
    UINT                         rtvDescriptorSize = 0;
};

