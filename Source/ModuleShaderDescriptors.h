#pragma once
#include "Module.h"
#include <d3d12.h>
#include <wrl/client.h>

using Microsoft::WRL::ComPtr;

class D3D12Module;

class ModuleShaderDescriptors : public Module
{
public:
    ModuleShaderDescriptors(D3D12Module* d3d12);

    bool init() override;

    UINT createSRV(ID3D12Resource* resource);
    UINT allocateDescriptor();
    D3D12_CPU_DESCRIPTOR_HANDLE getCPUHandle(UINT index);
    D3D12_GPU_DESCRIPTOR_HANDLE getGPUHandle(UINT index);
    ID3D12DescriptorHeap* getHeap() { return heap.Get(); }
    void reset() { nextFreeSlot = 0; }

private:
    static const UINT MAX_DESCRIPTORS = 256;

    D3D12Module* d3d12 = nullptr;
    ComPtr<ID3D12DescriptorHeap> heap;
    UINT descriptorSize = 0;
    UINT nextFreeSlot = 0;
};
