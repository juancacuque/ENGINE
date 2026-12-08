#include "Globals.h"
#include "ModuleScene.h"
#include "D3D12Module.h"
#include "ModuleResource.h"
#include "ReadData.h"
#include "SimpleMath.h"
#include "DebugDrawPass.h"
#include "debug_draw.hpp"
#include "ModuleShaderDescriptors.h"
#include "ImGuiPass.h"
#include "imgui.h"
#include "ModuleSampler.h"
#include "ModuleCamera.h"
#include "3rdParty/DirectXTex/DirectXTex.h"
#include <shellapi.h>
using namespace DirectX;
using namespace DirectX::SimpleMath;

struct Vertex
{
    Vector3 position;
    Vector2 uv;
};

ModuleScene::ModuleScene(D3D12Module* d3d12, ModuleResources* resources, ModuleShaderDescriptors* descriptors, ModuleSampler* samplers, ModuleCamera* camera, HWND hWnd) : d3d12(d3d12), resources(resources), descriptors(descriptors), samplers(samplers), camera(camera), hWnd(hWnd)
{
}

ModuleScene::~ModuleScene() = default;

bool ModuleScene::init()
{
    if (!createVertexBuffer())
        return false;

    if (!createRootSignature())
        return false;

    if (!createPipelineState())
        return false;

    texture = resources->createTextureFromFile(L"Assets/Textures/dog.dds");
    if (!texture)
        return false;

    textureSRV = descriptors->createSRV(texture.Get());

    debugDraw = std::make_unique<DebugDrawPass>(d3d12->getDevice(), d3d12->getCommandQueue());
    imguiPass = std::make_unique<ImGuiPass>(d3d12->getDevice(), hWnd);

    return true;
}

bool ModuleScene::createVertexBuffer()
{
    const Vertex vertices[6] =
    {
        { Vector3(-1.0f, -1.0f, 0.0f), Vector2(-0.2f,  1.2f) },
        { Vector3(-1.0f,  1.0f, 0.0f), Vector2(-0.2f, -0.2f) },
        { Vector3(1.0f,  1.0f, 0.0f), Vector2(1.2f, -0.2f) },
        { Vector3(-1.0f, -1.0f, 0.0f), Vector2(-0.2f,  1.2f) },
        { Vector3(1.0f,  1.0f, 0.0f), Vector2(1.2f, -0.2f) },
        { Vector3(1.0f, -1.0f, 0.0f), Vector2(1.2f,  1.2f) }
    };

    vertexBuffer = resources->createDefaultBuffer(vertices, sizeof(vertices));
    if (!vertexBuffer)
        return false;

    vertexBufferView.BufferLocation = vertexBuffer->GetGPUVirtualAddress();
    vertexBufferView.SizeInBytes = sizeof(vertices);
    vertexBufferView.StrideInBytes = sizeof(Vertex);

    return true;
}

bool ModuleScene::createRootSignature()
{
    CD3DX12_ROOT_SIGNATURE_DESC rootSignatureDesc;
    CD3DX12_ROOT_PARAMETER rootParameters[3] = {};
    CD3DX12_DESCRIPTOR_RANGE srvRange, sampRange;

    srvRange.Init(D3D12_DESCRIPTOR_RANGE_TYPE_SRV, 1, 0);
    
    sampRange.Init(D3D12_DESCRIPTOR_RANGE_TYPE_SAMPLER, 1, 0);

    rootParameters[0].InitAsConstants(sizeof(Matrix) / sizeof(UINT32), 0, 0, D3D12_SHADER_VISIBILITY_VERTEX);
    rootParameters[1].InitAsDescriptorTable(1, &srvRange, D3D12_SHADER_VISIBILITY_PIXEL);
    rootParameters[2].InitAsDescriptorTable(1, &sampRange, D3D12_SHADER_VISIBILITY_PIXEL);

    rootSignatureDesc.Init(3, rootParameters, 0, nullptr, D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT);

    ComPtr<ID3DBlob> blob;
    if (FAILED(D3D12SerializeRootSignature(&rootSignatureDesc, D3D_ROOT_SIGNATURE_VERSION_1, &blob, nullptr)))
        return false;

    if (FAILED(d3d12->getDevice()->CreateRootSignature(0, blob->GetBufferPointer(), blob->GetBufferSize(), IID_PPV_ARGS(&rootSignature))))
        return false;

    return true;
}
bool ModuleScene::createPipelineState()
{
    const D3D12_INPUT_ELEMENT_DESC inputLayout[] =
    {
        { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
        { "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 }
    };

    const std::vector<uint8_t> dataVS = DX::ReadData(L"SceneVS.cso");
    const std::vector<uint8_t> dataPS = DX::ReadData(L"ScenePS.cso");

    D3D12_GRAPHICS_PIPELINE_STATE_DESC psoDesc = {};
    psoDesc.pRootSignature = rootSignature.Get();
    psoDesc.VS = { dataVS.data(), dataVS.size() };
    psoDesc.PS = { dataPS.data(), dataPS.size() };
    psoDesc.InputLayout = { inputLayout, sizeof(inputLayout) / sizeof(D3D12_INPUT_ELEMENT_DESC) };
    psoDesc.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
    psoDesc.RTVFormats[0] = DXGI_FORMAT_R8G8B8A8_UNORM;
    psoDesc.NumRenderTargets = 1;
    psoDesc.SampleDesc = { 1, 0 };
    psoDesc.SampleMask = 0xffffffff;
    psoDesc.RasterizerState = CD3DX12_RASTERIZER_DESC(D3D12_DEFAULT);
    psoDesc.BlendState = CD3DX12_BLEND_DESC(D3D12_DEFAULT);
    psoDesc.DSVFormat = DXGI_FORMAT_D32_FLOAT;
    psoDesc.DepthStencilState = CD3DX12_DEPTH_STENCIL_DESC(D3D12_DEFAULT);

    if (FAILED(d3d12->getDevice()->CreateGraphicsPipelineState(&psoDesc, IID_PPV_ARGS(&pso))))
        return false;

    return true;
}

void ModuleScene::render()
{
    imguiPass->startFrame();

    if (ImGui::BeginMainMenuBar())
    {
        if (ImGui::BeginMenu("File"))
        {
            if (ImGui::MenuItem("Quit"))
                PostQuitMessage(0);
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("Help"))
        {
            if (ImGui::MenuItem("About"))
                showAbout = true;
            if (ImGui::MenuItem("GitHub page"))
                ShellExecuteA(nullptr, "open", "https://github.com/juancacuque/ENGINE", nullptr, nullptr, SW_SHOWNORMAL);
            ImGui::EndMenu();
        }
        ImGui::EndMainMenuBar();
    }

    if (showAbout)
    {
        ImGui::Begin("About", &showAbout, ImGuiWindowFlags_AlwaysAutoResize);
        ImGui::Text("ENGINE");
        ImGui::Text("A simple DirectX 12 quad and texture viewer.");
        ImGui::Text("Author: Juan Carlos");
        ImGui::Separator();
        ImGui::Text("Libraries:");
        ImGui::BulletText("Dear ImGui %s", IMGUI_VERSION);
        ImGui::BulletText("DirectXTex %d", DIRECTX_TEX_VERSION);
        ImGui::BulletText("DirectX Tool Kit (SimpleMath, Keyboard, Mouse)");
        ImGui::BulletText("debug-draw");
        ImGui::Separator();
        ImGui::Text("License: MIT");
        ImGui::End();
    }
    const char* samplerNames[] = { "Linear Wrap", "Point Wrap", "Linear Clamp", "Point Clamp" };

    ImGui::Begin("Viewer", nullptr, ImGuiWindowFlags_AlwaysAutoResize);
    ImGui::Text("FPS: %.1f", ImGui::GetIO().Framerate);
    ImGui::Checkbox("Show grid", &showGrid);
    ImGui::Checkbox("Show axis", &showAxis);
    ImGui::Combo("Sampler", &selectedSampler, samplerNames, IM_ARRAYSIZE(samplerNames));
    ImGui::End();

    ID3D12GraphicsCommandList* commandList = d3d12->getCommandList();
    commandList->Reset(d3d12->getCommandAllocator(), pso.Get());

    const CD3DX12_RESOURCE_BARRIER toRender = CD3DX12_RESOURCE_BARRIER::Transition(d3d12->getBackBuffer(),
        D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_RENDER_TARGET);
    commandList->ResourceBarrier(1, &toRender);

    const D3D12_CPU_DESCRIPTOR_HANDLE rtv = d3d12->getRenderTargetView();
    const D3D12_CPU_DESCRIPTOR_HANDLE dsv = d3d12->getDepthStencilView();
    const float clearColor[] = { 0.1f, 0.1f, 0.1f, 1.0f };
    commandList->OMSetRenderTargets(1, &rtv, FALSE, &dsv);
    commandList->ClearRenderTargetView(rtv, clearColor, 0, nullptr);
    commandList->ClearDepthStencilView(dsv, D3D12_CLEAR_FLAG_DEPTH, 1.0f, 0, 0, nullptr);

    const unsigned width = d3d12->getWindowWidth();
    const unsigned height = d3d12->getWindowHeight();
    const float aspect = float(width) / float(height);

    const Matrix model = Matrix::Identity;
    camera->SetAspectRatio(aspect);
    const Matrix view = camera->GetViewMatrix();
    const Matrix proj = camera->GetProjectionMatrix();
    const Matrix mvp = (model * view * proj).Transpose();

    commandList->SetGraphicsRootSignature(rootSignature.Get());
    commandList->SetGraphicsRoot32BitConstants(0, sizeof(Matrix) / sizeof(UINT32), &mvp, 0);

    ID3D12DescriptorHeap* descriptorHeaps[] = { descriptors->getHeap(), samplers->getHeap() };
    commandList->SetDescriptorHeaps(2, descriptorHeaps);
    commandList->SetGraphicsRootDescriptorTable(1, descriptors->getGPUHandle(textureSRV));
    commandList->SetGraphicsRootDescriptorTable(2, samplers->GetGPUHandle(selectedSampler));

    commandList->IASetVertexBuffers(0, 1, &vertexBufferView);

    const D3D12_VIEWPORT viewport = { 0.0f, 0.0f, float(width), float(height), 0.0f, 1.0f };
    const D3D12_RECT scissor = { 0, 0, LONG(width), LONG(height) };
    commandList->RSSetViewports(1, &viewport);
    commandList->RSSetScissorRects(1, &scissor);

    commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    commandList->DrawInstanced(6, 1, 0, 0);

    if (showGrid)
        dd::xzSquareGrid(-10.0f, 10.0f, 0.0f, 1.0f, dd::colors::LightGray);
    if (showAxis)
        dd::axisTriad(ddConvert(Matrix::Identity), 0.1f, 1.0f);
    debugDraw->record(commandList, width, height, view, proj);

    imguiPass->record(commandList);

    const CD3DX12_RESOURCE_BARRIER toPresent = CD3DX12_RESOURCE_BARRIER::Transition(d3d12->getBackBuffer(),
        D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_PRESENT);
    commandList->ResourceBarrier(1, &toPresent);

    commandList->Close();
    ID3D12CommandList* lists[] = { commandList };
    d3d12->getCommandQueue()->ExecuteCommandLists(1, lists);
}