#pragma once
#include "Module.h"
#include <d3d12.h>
#include <wrl/client.h>
#include "3rdParty/DirectXTex/d3dx12.h"
using Microsoft::WRL::ComPtr;

class D3D12Module;
class ModuleResources;

class ModuleScene : public Module
{
public:
    ModuleScene(D3D12Module* d3d12, ModuleResources* resources);

    bool init() override;
    void render() override;
private:
    bool createVertexBuffer();
    bool createRootSignature();
    bool createPipelineState();

    ComPtr<ID3D12RootSignature> rootSignature;
    ComPtr<ID3D12PipelineState> pso;
private:
    D3D12Module* d3d12 = nullptr;
    ModuleResources* resources = nullptr;

    ComPtr<ID3D12Resource> vertexBuffer;
    D3D12_VERTEX_BUFFER_VIEW vertexBufferView = {};
};