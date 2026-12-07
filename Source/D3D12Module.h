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
    void resize();

    void preRender() override;
    void postRender() override;

    ID3D12GraphicsCommandList* getCommandList() { return commandList.Get(); }
    ID3D12CommandAllocator* getCommandAllocator() { return commandAllocators[currentIndex].Get(); }
    ID3D12Resource* getBackBuffer() { return backBuffers[currentIndex].Get(); }
    ID3D12CommandQueue* getCommandQueue() { return commandQueue.Get(); }
    D3D12_CPU_DESCRIPTOR_HANDLE getRenderTargetView();

    ID3D12Device5* getDevice() const { return device.Get(); }

    unsigned getWindowWidth() const { return windowWidth; }
    unsigned getWindowHeight() const { return windowHeight; }
    D3D12_CPU_DESCRIPTOR_HANDLE getDepthStencilView() const { return dsvHeap->GetCPUDescriptorHandleForHeapStart(); }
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
    bool createDepthBuffer();
private:
    static const UINT BUFFER_COUNT = 2;
    UINT currentIndex = 0;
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

    ComPtr<ID3D12Resource>       depthBuffer;
    ComPtr<ID3D12DescriptorHeap> dsvHeap;

    ComPtr<ID3D12CommandAllocator>    commandAllocators[BUFFER_COUNT];
    ComPtr<ID3D12GraphicsCommandList> commandList;

    ComPtr<ID3D12Fence> fence;
    HANDLE              fenceEvent = NULL;
    UINT64              fenceCounter = 0;
    UINT64              fenceValues[BUFFER_COUNT] = {};
    
};