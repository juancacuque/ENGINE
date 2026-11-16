#pragma once
#include "Module.h"
#include <wrl/client.h>
#include <dxgi1_6.h>

using Microsoft::WRL::ComPtr;

class D3D12Module : public Module
{
public:
    D3D12Module(HWND hWnd);

    bool init() override;
    bool cleanUp() override;
    void flush();

private:
    void enableDebugLayer();
    bool createFactory();
    bool createDevice();
    bool setupInfoQueue();
    bool createCommandQueue();
    bool createSwapChain();
    bool createRenderTargets();
    bool createCommandAllocators();
    bool createFence();

private:
    static const UINT BUFFER_COUNT = 2;

    HWND     hWnd = NULL;
    unsigned windowWidth = 0;
    unsigned windowHeight = 0;

    ComPtr<IDXGIFactory6> factory;
    ComPtr<IDXGIAdapter4> adapter;
    ComPtr<ID3D12Device5> device;

    ComPtr<ID3D12CommandQueue>   commandQueue;
    ComPtr<IDXGISwapChain4>      swapChain;
    ComPtr<ID3D12Resource>       backBuffers[BUFFER_COUNT];
    ComPtr<ID3D12DescriptorHeap> rtvHeap;
    UINT                         rtvDescriptorSize = 0;

    ComPtr<ID3D12CommandAllocator>    commandAllocators[BUFFER_COUNT];
    ComPtr<ID3D12GraphicsCommandList> commandList;

    ComPtr<ID3D12Fence> fence;
    HANDLE              fenceEvent = NULL;
    UINT64              fenceCounter = 0;
    UINT64              fenceValues[BUFFER_COUNT] = {};
};