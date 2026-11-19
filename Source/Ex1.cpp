#include "Globals.h"
#include "Ex1.h"
#include "D3D12Module.h"

static D3D12_RESOURCE_BARRIER transition(ID3D12Resource* resource,
    D3D12_RESOURCE_STATES before,
    D3D12_RESOURCE_STATES after)
{
    D3D12_RESOURCE_BARRIER barrier = {};
    barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    barrier.Transition.pResource = resource;
    barrier.Transition.StateBefore = before;
    barrier.Transition.StateAfter = after;
    barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
    return barrier;
}

void Exercise1::render()
{
    ID3D12GraphicsCommandList* list = d3d12->getCommandList();

    list->Reset(d3d12->getCommandAllocator(), nullptr);

    D3D12_RESOURCE_BARRIER toRender = transition(d3d12->getBackBuffer(),
        D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_RENDER_TARGET);
    list->ResourceBarrier(1, &toRender);

    float red[] = { 1.0f, 0.0f, 0.0f, 1.0f };
    list->ClearRenderTargetView(d3d12->getRenderTargetView(), red, 0, nullptr);

    D3D12_RESOURCE_BARRIER toPresent = transition(d3d12->getBackBuffer(),
        D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_PRESENT);
    list->ResourceBarrier(1, &toPresent);

    list->Close();
    ID3D12CommandList* lists[] = { list };
    d3d12->getCommandQueue()->ExecuteCommandLists(1, lists);
}
