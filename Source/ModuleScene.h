#pragma once
#include "Module.h"
#include <d3d12.h>
#include <wrl/client.h>
#include <memory>

using Microsoft::WRL::ComPtr;

class D3D12Module;
class ModuleResources;
class DebugDrawPass;

class ModuleScene : public Module
{
public:
    ModuleScene(D3D12Module* d3d12, ModuleResources* resources);
    ~ModuleScene();

    bool init() override;
    void render() override;

private:
    bool createVertexBuffer();
    bool createRootSignature();
    bool createPipelineState();

private:
    D3D12Module* d3d12 = nullptr;
    ModuleResources* resources = nullptr;

    ComPtr<ID3D12Resource> vertexBuffer;
    D3D12_VERTEX_BUFFER_VIEW vertexBufferView = {};
    ComPtr<ID3D12RootSignature> rootSignature;
    ComPtr<ID3D12PipelineState> pso;

    ComPtr<ID3D12Resource> texture;

    std::unique_ptr<DebugDrawPass> debugDraw;
};