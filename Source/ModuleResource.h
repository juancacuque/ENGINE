#pragma once
#include "Module.h"
#include <d3d12.h>
#include <wrl/client.h>

using Microsoft::WRL::ComPtr;

class D3D12Module;

class ModuleResources : public Module
{
public:
    explicit ModuleResources(D3D12Module* d3d12);

    bool init() override;
    bool cleanUp() override;

    ComPtr<ID3D12Resource> createUploadBuffer(const void* data, size_t size) const;
    ComPtr<ID3D12Resource> createDefaultBuffer(const void* data, size_t size);
    ComPtr<ID3D12Resource> createTextureFromFile(const wchar_t* filePath);
private:
    D3D12Module* d3d12 = nullptr;
    ComPtr<ID3D12CommandAllocator> commandAllocator;
    ComPtr<ID3D12GraphicsCommandList> commandList;
};
