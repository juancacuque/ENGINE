#pragma once
#include "Module.h"
#include <d3d12.h>
#include <wrl/client.h>

using Microsoft::WRL::ComPtr;

class D3D12Module;

class ModuleSampler : public Module
{
public:
    explicit ModuleSampler(D3D12Module* d3d12);

    bool init() override;

    D3D12_CPU_DESCRIPTOR_HANDLE GetCPUHandle(int index);
    D3D12_GPU_DESCRIPTOR_HANDLE GetGPUHandle(int index);
    ID3D12DescriptorHeap* getHeap() const { return samplerHeap.Get(); }

private:
    void CreateDefaultSamplers(ID3D12Device* device);

private:
    static const UINT MAX_SAMPLERS = 4;

    D3D12Module* d3d12 = nullptr;
    ComPtr<ID3D12DescriptorHeap> samplerHeap;
    UINT samplerDescriptorSize = 0;
};