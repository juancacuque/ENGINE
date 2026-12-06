#include "Globals.h"
#include "ModuleSampler.h"
#include "D3D12Module.h"
#include "3rdParty/DirectXTex/d3dx12.h"
#include <iterator>

ModuleSampler::ModuleSampler(D3D12Module* d3d12) : d3d12(d3d12)
{
}

bool ModuleSampler::init()
{
    ID3D12Device* device = d3d12->getDevice();

    D3D12_DESCRIPTOR_HEAP_DESC heapDesc = {};
    heapDesc.NumDescriptors = MAX_SAMPLERS;
    heapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER;
    heapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
    if (FAILED(device->CreateDescriptorHeap(&heapDesc, IID_PPV_ARGS(&samplerHeap))))
        return false;

    samplerDescriptorSize = device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER);
    CreateDefaultSamplers(device);

    return true;
}

D3D12_CPU_DESCRIPTOR_HANDLE ModuleSampler::GetCPUHandle(int index)
{
    return CD3DX12_CPU_DESCRIPTOR_HANDLE(samplerHeap->GetCPUDescriptorHandleForHeapStart(), index, samplerDescriptorSize);
}

D3D12_GPU_DESCRIPTOR_HANDLE ModuleSampler::GetGPUHandle(int index)
{
    return CD3DX12_GPU_DESCRIPTOR_HANDLE(samplerHeap->GetGPUDescriptorHandleForHeapStart(), index, samplerDescriptorSize);
}

void ModuleSampler::CreateDefaultSamplers(ID3D12Device* device)
{
    D3D12_CPU_DESCRIPTOR_HANDLE cpuHandle = samplerHeap->GetCPUDescriptorHandleForHeapStart();

    // Same order as the names in the Viewer combo
    D3D12_SAMPLER_DESC samplers[] = {
        {   // Linear wrap
            D3D12_FILTER_MIN_MAG_MIP_LINEAR,
            D3D12_TEXTURE_ADDRESS_MODE_WRAP, D3D12_TEXTURE_ADDRESS_MODE_WRAP, D3D12_TEXTURE_ADDRESS_MODE_WRAP,
            0.0f, 1, D3D12_COMPARISON_FUNC_NEVER, { 0, 0, 0, 0 }, 0.0f, D3D12_FLOAT32_MAX
        },
        {   // Point wrap
            D3D12_FILTER_MIN_MAG_MIP_POINT,
            D3D12_TEXTURE_ADDRESS_MODE_WRAP, D3D12_TEXTURE_ADDRESS_MODE_WRAP, D3D12_TEXTURE_ADDRESS_MODE_WRAP,
            0.0f, 1, D3D12_COMPARISON_FUNC_NEVER, { 0, 0, 0, 0 }, 0.0f, D3D12_FLOAT32_MAX
        },
        {   // Linear clamp
            D3D12_FILTER_MIN_MAG_MIP_LINEAR,
            D3D12_TEXTURE_ADDRESS_MODE_CLAMP, D3D12_TEXTURE_ADDRESS_MODE_CLAMP, D3D12_TEXTURE_ADDRESS_MODE_CLAMP,
            0.0f, 1, D3D12_COMPARISON_FUNC_NEVER, { 0, 0, 0, 0 }, 0.0f, D3D12_FLOAT32_MAX
        },
        {   // Point clamp
            D3D12_FILTER_MIN_MAG_MIP_POINT,
            D3D12_TEXTURE_ADDRESS_MODE_CLAMP, D3D12_TEXTURE_ADDRESS_MODE_CLAMP, D3D12_TEXTURE_ADDRESS_MODE_CLAMP,
            0.0f, 1, D3D12_COMPARISON_FUNC_NEVER, { 0, 0, 0, 0 }, 0.0f, D3D12_FLOAT32_MAX
        }
    };

    for (size_t i = 0; i < std::size(samplers); ++i)
    {
        device->CreateSampler(&samplers[i], cpuHandle);
        cpuHandle.ptr += samplerDescriptorSize;
    }
}