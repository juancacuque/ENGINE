#include "Globals.h"
#include "ModuleScene.h"
#include "D3D12Module.h"
#include "ModuleResource.h"

struct Vertex
{
    float x, y, z;
};

ModuleScene::ModuleScene(D3D12Module* d3d12, ModuleResources* resources)
    : d3d12(d3d12), resources(resources)
{
}

bool ModuleScene::init()
{
    if (!createVertexBuffer())
        return false;

    return true;
}

bool ModuleScene::createVertexBuffer()
{
    const Vertex vertices[3] =
    {
        { -1.0f, -1.0f, 0.0f },
        {  0.0f,  1.0f, 0.0f },
        {  1.0f, -1.0f, 0.0f }
    };

    vertexBuffer = resources->createDefaultBuffer(vertices, sizeof(vertices));
    if (!vertexBuffer)
        return false;

    vertexBufferView.BufferLocation = vertexBuffer->GetGPUVirtualAddress();
    vertexBufferView.SizeInBytes = sizeof(vertices);
    vertexBufferView.StrideInBytes = sizeof(Vertex);

    return true;
}