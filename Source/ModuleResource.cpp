#include "Globals.h"
#include "ModuleResource.h"
#include "D3D12Module.h"
#include "3rdParty/DirectXTex/d3dx12.h"
#include <cstring>
#include "3rdParty/DirectXTex/DirectXTex.h"
#include <filesystem>
#include <vector>

using namespace DirectX;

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
ComPtr<ID3D12Resource> ModuleResources::createTextureFromFile(const wchar_t* filePath)
{
    ScratchImage image;
    const std::wstring ext = std::filesystem::path(filePath).extension();
    HRESULT hr;
    if (_wcsicmp(ext.c_str(), L".dds") == 0)
        hr = LoadFromDDSFile(filePath, DDS_FLAGS_NONE, nullptr, image);
    else if (_wcsicmp(ext.c_str(), L".tga") == 0)
        hr = LoadFromTGAFile(filePath, nullptr, image);
    else
        hr = LoadFromWICFile(filePath, WIC_FLAGS_NONE, nullptr, image);
    if (FAILED(hr))
        return nullptr;

    //PNG/JPG load with a single mip, so generate the full chain
    if (image.GetMetadata().mipLevels == 1 && !IsCompressed(image.GetMetadata().format))
    {
        ScratchImage mipChain;
        if (SUCCEEDED(GenerateMipMaps(image.GetImages(), image.GetImageCount(),
            image.GetMetadata(), TEX_FILTER_DEFAULT, 0, mipChain)))
            image = std::move(mipChain);
    }

    const TexMetadata& metaData = image.GetMetadata();

    const D3D12_RESOURCE_DESC desc = CD3DX12_RESOURCE_DESC::Tex2D(metaData.format, UINT64(metaData.width),
        UINT(metaData.height), UINT16(metaData.arraySize), UINT16(metaData.mipLevels));
    const CD3DX12_HEAP_PROPERTIES heap(D3D12_HEAP_TYPE_DEFAULT);

    ID3D12Device* device = d3d12->getDevice();
    ComPtr<ID3D12Resource> texture;
    if (FAILED(device->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &desc,
        D3D12_RESOURCE_STATE_COPY_DEST, nullptr, IID_PPV_ARGS(&texture))))
        return nullptr;

    //DEFAULT heap can't be mapped, so we copy through an UPLOAD staging buffer
    const UINT64 size = GetRequiredIntermediateSize(texture.Get(), 0, UINT(image.GetImageCount()));
    const CD3DX12_HEAP_PROPERTIES uploadHeap(D3D12_HEAP_TYPE_UPLOAD);
    const CD3DX12_RESOURCE_DESC bufferDesc = CD3DX12_RESOURCE_DESC::Buffer(size);
    ComPtr<ID3D12Resource> stagingBuffer;
    if (FAILED(device->CreateCommittedResource(&uploadHeap, D3D12_HEAP_FLAG_NONE, &bufferDesc,
        D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&stagingBuffer))))
        return nullptr;

    std::vector<D3D12_SUBRESOURCE_DATA> subData;
    subData.reserve(image.GetImageCount());
    for (size_t item = 0; item < metaData.arraySize; ++item)
    {
        for (size_t level = 0; level < metaData.mipLevels; ++level)
        {
            const Image* subImg = image.GetImage(level, item, 0);
            D3D12_SUBRESOURCE_DATA data = { subImg->pixels,
                static_cast<LONG_PTR>(subImg->rowPitch), static_cast<LONG_PTR>(subImg->slicePitch) };
            subData.push_back(data);
        }
    }

    commandAllocator->Reset();
    commandList->Reset(commandAllocator.Get(), nullptr);
    UpdateSubresources(commandList.Get(), texture.Get(), stagingBuffer.Get(), 0, 0,
        UINT(image.GetImageCount()), subData.data());

    const CD3DX12_RESOURCE_BARRIER barrier = CD3DX12_RESOURCE_BARRIER::Transition(texture.Get(),
        D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
    commandList->ResourceBarrier(1, &barrier);

    commandList->Close();
    ID3D12CommandList* lists[] = { commandList.Get() };
    d3d12->getCommandQueue()->ExecuteCommandLists(1, lists);

    //The staging buffer must stay alive until the copy finishes
    d3d12->flush();

    return texture;
}