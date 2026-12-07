#include "Globals.h"
#include "D3D12Module.h"
#include "3rdParty/DirectXTex/d3dx12.h"
D3D12Module::D3D12Module(HWND wnd) : hWnd(wnd)
{
}

bool D3D12Module::init()
{
#if defined(_DEBUG)
    enableDebugLayer();
#endif

    if (!createFactory())
    {
        return false;
    }
    if (!createDevice())
    {
        return false;
    }

#if defined(_DEBUG)
    if (!setupInfoQueue())
    {
        return false;
    }
#endif

    if (!createCommandQueue())
    {
        return false;
    }
    if (!createSwapChain())
    {
        return false;
    }
    if (!createRenderTargets())
    {
        return false;
    }
    if (!createDepthBuffer())
    {
        return false;
    }
    if (!createCommandAllocators())
    {
        return false;
    }
    if (!createFence())
    {
        return false;
    }
    return true;
}

bool D3D12Module::cleanUp()
{
    flush();
    if (fenceEvent) CloseHandle(fenceEvent);
    fenceEvent = NULL;
    return true;
}

void D3D12Module::flush()
{
    commandQueue->Signal(fence.Get(), ++fenceCounter);
    fence->SetEventOnCompletion(fenceCounter, fenceEvent);
    WaitForSingleObject(fenceEvent, INFINITE);
}

void D3D12Module::resize()
{
    RECT rect = {};
    GetClientRect(hWnd, &rect);
    const unsigned newWidth = unsigned(rect.right - rect.left);
    const unsigned newHeight = unsigned(rect.bottom - rect.top);

    if (!swapChain || newWidth == 0 || newHeight == 0)
        return;
    if (newWidth == windowWidth && newHeight == windowHeight)
        return;

    flush();

    for (UINT i = 0; i < BUFFER_COUNT; ++i)
        backBuffers[i].Reset();
    depthBuffer.Reset();

    if (FAILED(swapChain->ResizeBuffers(BUFFER_COUNT, newWidth, newHeight, DXGI_FORMAT_R8G8B8A8_UNORM, 0)))
        return;

    windowWidth = newWidth;
    windowHeight = newHeight;
    currentIndex = swapChain->GetCurrentBackBufferIndex();

    createRenderTargets();
    createDepthBuffer();
}

void D3D12Module::preRender()
{
    currentIndex = swapChain->GetCurrentBackBufferIndex();

    if (fence->GetCompletedValue() < fenceValues[currentIndex])
    {
        fence->SetEventOnCompletion(fenceValues[currentIndex], fenceEvent);
        WaitForSingleObject(fenceEvent, INFINITE);
    }
    commandAllocators[currentIndex]->Reset();
}

void D3D12Module::postRender()
{
    swapChain->Present(1, 0);
    fenceValues[currentIndex] = ++fenceCounter;
    commandQueue->Signal(fence.Get(), fenceCounter);
}

D3D12_CPU_DESCRIPTOR_HANDLE D3D12Module::getRenderTargetView()
{
    D3D12_CPU_DESCRIPTOR_HANDLE handle = rtvHeap->GetCPUDescriptorHandleForHeapStart();
    handle.ptr += currentIndex * rtvDescriptorSize;
    return handle;
}

void D3D12Module::enableDebugLayer()
{
    ComPtr<ID3D12Debug> debugController;
    if (SUCCEEDED(D3D12GetDebugInterface(IID_PPV_ARGS(&debugController))))
        debugController->EnableDebugLayer();
}

bool D3D12Module::createFactory()
{
    UINT flags = 0;
#if defined(_DEBUG)
    flags |= DXGI_CREATE_FACTORY_DEBUG;
#endif
    return SUCCEEDED(CreateDXGIFactory2(flags, IID_PPV_ARGS(&factory)));
}

bool D3D12Module::createDevice()
{
    if (FAILED(factory->EnumAdapterByGpuPreference(0, DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE, IID_PPV_ARGS(&adapter))))
        return false;

    return SUCCEEDED(D3D12CreateDevice(adapter.Get(), D3D_FEATURE_LEVEL_12_0, IID_PPV_ARGS(&device)));
}

bool D3D12Module::setupInfoQueue()
{
    ComPtr<ID3D12InfoQueue> infoQueue;
    if (FAILED(device.As(&infoQueue)))
        return false;

    infoQueue->SetBreakOnSeverity(D3D12_MESSAGE_SEVERITY_CORRUPTION, TRUE);
    infoQueue->SetBreakOnSeverity(D3D12_MESSAGE_SEVERITY_ERROR, TRUE);
    infoQueue->SetBreakOnSeverity(D3D12_MESSAGE_SEVERITY_WARNING, TRUE);
    return true;
}


bool D3D12Module::createCommandQueue()
{
    D3D12_COMMAND_QUEUE_DESC desc = {};
    desc.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;
    desc.Priority = D3D12_COMMAND_QUEUE_PRIORITY_NORMAL;
    desc.Flags = D3D12_COMMAND_QUEUE_FLAG_NONE;

    return SUCCEEDED(device->CreateCommandQueue(&desc, IID_PPV_ARGS(&commandQueue)));
}

bool D3D12Module::createSwapChain()
{
    RECT rect = {};
    GetClientRect(hWnd, &rect);
    windowWidth = unsigned(rect.right - rect.left);
    windowHeight = unsigned(rect.bottom - rect.top);

    DXGI_SWAP_CHAIN_DESC1 desc = {};
    desc.Width = windowWidth;
    desc.Height = windowHeight;
    desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    desc.Stereo = FALSE;
    desc.SampleDesc = { 1, 0 };
    desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    desc.BufferCount = BUFFER_COUNT;
    desc.Scaling = DXGI_SCALING_STRETCH;
    desc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
    desc.AlphaMode = DXGI_ALPHA_MODE_UNSPECIFIED;
    desc.Flags = 0;

    ComPtr<IDXGISwapChain1> swapChain1;
    if (FAILED(factory->CreateSwapChainForHwnd(commandQueue.Get(), hWnd, &desc, nullptr, nullptr, &swapChain1)))
        return false;

    return SUCCEEDED(swapChain1.As(&swapChain));
}

bool D3D12Module::createRenderTargets()
{
    D3D12_DESCRIPTOR_HEAP_DESC desc = {};
    desc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
    desc.NumDescriptors = BUFFER_COUNT;
    desc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_NONE;

    if (FAILED(device->CreateDescriptorHeap(&desc, IID_PPV_ARGS(&rtvHeap))))
        return false;

    rtvDescriptorSize = device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);
    D3D12_CPU_DESCRIPTOR_HANDLE rtvHandle = rtvHeap->GetCPUDescriptorHandleForHeapStart();

    for (UINT i = 0; i < BUFFER_COUNT; ++i)
    {
        if (FAILED(swapChain->GetBuffer(i, IID_PPV_ARGS(&backBuffers[i]))))
            return false;

        device->CreateRenderTargetView(backBuffers[i].Get(), nullptr, rtvHandle);
        rtvHandle.ptr += rtvDescriptorSize;
    }
    return true;
}

bool D3D12Module::createCommandAllocators()
{
    for (UINT i = 0; i < BUFFER_COUNT; ++i)
    {
        if (FAILED(device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&commandAllocators[i]))))
            return false;
    }

    return SUCCEEDED(device->CreateCommandList1(0, D3D12_COMMAND_LIST_TYPE_DIRECT,
        D3D12_COMMAND_LIST_FLAG_NONE, IID_PPV_ARGS(&commandList)));
}

bool D3D12Module::createFence()
{
    if (FAILED(device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&fence))))
        return false;

    fenceEvent = CreateEvent(nullptr, FALSE, FALSE, nullptr);
    return fenceEvent != NULL;
}

bool D3D12Module::createDepthBuffer()
{
    const CD3DX12_HEAP_PROPERTIES heapProps(D3D12_HEAP_TYPE_DEFAULT);
    const CD3DX12_RESOURCE_DESC desc = CD3DX12_RESOURCE_DESC::Tex2D(DXGI_FORMAT_D32_FLOAT, windowWidth, windowHeight,
        1, 1, 1, 0, D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL);

    D3D12_CLEAR_VALUE clearValue = {};
    clearValue.Format = DXGI_FORMAT_D32_FLOAT;
    clearValue.DepthStencil.Depth = 1.0f;
    clearValue.DepthStencil.Stencil = 0;

    if (FAILED(device->CreateCommittedResource(&heapProps, D3D12_HEAP_FLAG_NONE, &desc,
        D3D12_RESOURCE_STATE_DEPTH_WRITE, &clearValue, IID_PPV_ARGS(&depthBuffer))))
        return false;

    D3D12_DESCRIPTOR_HEAP_DESC heapDesc = {};
    heapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_DSV;
    heapDesc.NumDescriptors = 1;
    heapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_NONE;

    if (FAILED(device->CreateDescriptorHeap(&heapDesc, IID_PPV_ARGS(&dsvHeap))))
        return false;

    device->CreateDepthStencilView(depthBuffer.Get(), nullptr, dsvHeap->GetCPUDescriptorHandleForHeapStart());
    return true;
}