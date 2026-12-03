#include "Globals.h"
#include "ModuleShaderDescriptors.h"
#include "D3D12Module.h"
#include "3rdParty/DirectXTex/d3dx12.h"

ModuleShaderDescriptors::ModuleShaderDescriptors(D3D12Module* d3d12) : d3d12(d3d12)
{
}

bool ModuleShaderDescriptors::init()
{
    D3D12_DESCRIPTOR_HEAP_DESC desc = {};
    desc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
    desc.NumDescriptors = MAX_DESCRIPTORS;
    desc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;

    if (FAILED(d3d12->getDevice()->CreateDescriptorHeap(&desc, IID_PPV_ARGS(&heap))))
        return false;

    descriptorSize = d3d12->getDevice()->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
    return true;
}

UINT ModuleShaderDescriptors::allocateDescriptor()
{
    return nextFreeSlot++;
}

UINT ModuleShaderDescriptors::createSRV(ID3D12Resource* resource)
{
    const UINT index = allocateDescriptor();
    d3d12->getDevice()->CreateShaderResourceView(resource, nullptr, getCPUHandle(index));
    return index;
}

D3D12_CPU_DESCRIPTOR_HANDLE ModuleShaderDescriptors::getCPUHandle(UINT index)
{
    return CD3DX12_CPU_DESCRIPTOR_HANDLE(heap->GetCPUDescriptorHandleForHeapStart(), index, descriptorSize);
}

D3D12_GPU_DESCRIPTOR_HANDLE ModuleShaderDescriptors::getGPUHandle(UINT index)
{
    return CD3DX12_GPU_DESCRIPTOR_HANDLE(heap->GetGPUDescriptorHandleForHeapStart(), index, descriptorSize);
}
