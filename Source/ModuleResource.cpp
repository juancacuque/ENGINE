#include "Globals.h"
#include "ModuleResource.h"
#include "D3D12Module.h"
#include "3rdParty/DirectXTex/d3dx12.h"
#include <cstring>

ModuleResources::ModuleResources(D3D12Module* d3d12) : d3d12(d3d12)
{
}

bool ModuleResources::init()
{
    ID3D12Device* device = d3d12->getDevice();

    if (FAILED(device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&commandAllocator))))
        return false;

    if (FAILED(device->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, commandAllocator.Get(), nullptr, IID_PPV_ARGS(&commandList))))
        return false;

    commandList->Close();
    return true;
}

bool ModuleResources::cleanUp()
{
    return true;
}

ComPtr<ID3D12Resource> ModuleResources::createUploadBuffer(const void* data, size_t size) const
{
    ComPtr<ID3D12Resource> buffer;

    const CD3DX12_HEAP_PROPERTIES heapProps(D3D12_HEAP_TYPE_UPLOAD);
    const CD3DX12_RESOURCE_DESC desc = CD3DX12_RESOURCE_DESC::Buffer(size);

    if (FAILED(d3d12->getDevice()->CreateCommittedResource(&heapProps, D3D12_HEAP_FLAG_NONE, &desc,
        D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&buffer))))
        return nullptr;

    void* pData = nullptr;
    const CD3DX12_RANGE readRange(0, 0);
    if (FAILED(buffer->Map(0, &readRange, &pData)))
        return nullptr;

    memcpy(pData, data, size);
    buffer->Unmap(0, nullptr);

    return buffer;
}

ComPtr<ID3D12Resource> ModuleResources::createDefaultBuffer(const void* data, size_t size)
{
    ComPtr<ID3D12Resource> staging = createUploadBuffer(data, size);
    if (!staging)
        return nullptr;

    ComPtr<ID3D12Resource> buffer;
    const CD3DX12_HEAP_PROPERTIES heapProps(D3D12_HEAP_TYPE_DEFAULT);
    const CD3DX12_RESOURCE_DESC desc = CD3DX12_RESOURCE_DESC::Buffer(size);

    if (FAILED(d3d12->getDevice()->CreateCommittedResource(&heapProps, D3D12_HEAP_FLAG_NONE, &desc,
        D3D12_RESOURCE_STATE_COMMON, nullptr, IID_PPV_ARGS(&buffer))))
        return nullptr;

    commandAllocator->Reset();
    commandList->Reset(commandAllocator.Get(), nullptr);
    commandList->CopyResource(buffer.Get(), staging.Get());
    commandList->Close();

    ID3D12CommandList* lists[] = { commandList.Get() };
    d3d12->getCommandQueue()->ExecuteCommandLists(1, lists);
    d3d12->flush();

    return buffer;
}