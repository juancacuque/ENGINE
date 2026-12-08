#pragma once
#include "Module.h"
#include <d3d12.h>
#include <wrl/client.h>
#include <memory>

using Microsoft::WRL::ComPtr;

class D3D12Module;
class ModuleResources;
class ModuleShaderDescriptors;
class ModuleSampler;
class DebugDrawPass;
class ImGuiPass;
class ModuleCamera;

class ModuleScene : public Module
{
public:
    ModuleScene(D3D12Module* d3d12, ModuleResources* resources, ModuleShaderDescriptors* descriptors, ModuleSampler* samplers, ModuleCamera* camera, HWND hWnd);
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
    ModuleShaderDescriptors* descriptors = nullptr;
    ModuleSampler* samplers = nullptr;
    HWND hWnd = nullptr;
    ModuleCamera* camera = nullptr;

    ComPtr<ID3D12Resource> vertexBuffer;
    D3D12_VERTEX_BUFFER_VIEW vertexBufferView = {};
    ComPtr<ID3D12RootSignature> rootSignature;
    ComPtr<ID3D12PipelineState> pso;

    ComPtr<ID3D12Resource> texture;
    UINT textureSRV = 0;

    std::unique_ptr<DebugDrawPass> debugDraw;
    std::unique_ptr<ImGuiPass> imguiPass;

    bool showGrid = true;
    bool showAxis = true;
    int selectedSampler = 0;
    bool showAbout = false;
};