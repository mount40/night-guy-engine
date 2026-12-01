#include "renderer.h"

// D3D12 & DXGI
#include <d3d12.h>
#include <dxgi1_6.h>
#include <wrl.h>    // For Microsoft::WRL::ComPtr smart pointer
#include <cstdint>  // For uint32_t, etc.
#include <vector>

// Linker note: you must link d3d12.lib and dxgi.lib (and dxguid.lib for debug, if needed).

using Microsoft::WRL::ComPtr;

// Constants
static const UINT FrameCount = 2; // double-buffering for simplicity

// Globals (for brevity). In a real engine, you'd wrap these in a class/struct.
static ComPtr<ID3D12Device>            g_Device;
static ComPtr<IDXGISwapChain3>         g_SwapChain;
static ComPtr<ID3D12CommandQueue>      g_CommandQueue;
static ComPtr<ID3D12DescriptorHeap>    g_RTVDescriptorHeap;
static UINT                            g_RTVDescriptorSize = 0;
static ComPtr<ID3D12Resource>          g_RenderTargets[FrameCount];
static ComPtr<ID3D12CommandAllocator>  g_CommandAllocators[FrameCount];
static ComPtr<ID3D12GraphicsCommandList> g_CommandList;
static ComPtr<ID3D12PipelineState>     g_PipelineState;
static ComPtr<ID3D12RootSignature>     g_RootSignature;

// Fence objects
static ComPtr<ID3D12Fence> g_Fence;
static UINT64              g_FenceValue   = 0;
static HANDLE              g_FenceEvent   = nullptr;

// Current back buffer index
static UINT g_FrameIndex = 0;

// Vertex buffer
static ComPtr<ID3D12Resource> g_VertexBuffer;
static D3D12_VERTEX_BUFFER_VIEW g_VertexBufferView;

// A helper for waiting on GPU
static void WaitForGPU()
{
    // Signal and increment the fence value
    const UINT64 fenceVal = ++g_FenceValue;
    g_CommandQueue->Signal(g_Fence.Get(), fenceVal);

    // Wait until the fence is completed
    if (g_Fence->GetCompletedValue() < fenceVal)
    {
        g_Fence->SetEventOnCompletion(fenceVal, g_FenceEvent);
        WaitForSingleObject(g_FenceEvent, INFINITE);
    }
}

// A minimal vertex
struct Vertex
{
    float position[3];
    float color[3];
};

//--------------------------------------------------------------------------------------
// Create basic pipeline and resources
//--------------------------------------------------------------------------------------
bool renderer_init(void* window_handle, ui32 width, ui32 height) {
    HRESULT hr;

    // 1) Create DXGI Factory
    ComPtr<IDXGIFactory4> factory;
    UINT createFactoryFlags = 0;
    #if defined(_DEBUG)
    // If you want the debug layer, uncomment:
    // createFactoryFlags = DXGI_CREATE_FACTORY_DEBUG;
    #endif

    hr = CreateDXGIFactory2(createFactoryFlags, IID_PPV_ARGS(&factory));
    if (FAILED(hr))
        return false;

    // 2) Create hardware device
    //    We pick the first hardware adapter that supports D3D12.
    ComPtr<IDXGIAdapter1> hardwareAdapter;
    {
        ComPtr<IDXGIAdapter1> adapter;
        SIZE_T maxVRAM = 0;
        for (UINT adapterIndex = 0;
             factory->EnumAdapters1(adapterIndex, &adapter) != DXGI_ERROR_NOT_FOUND;
             ++adapterIndex)
        {
            DXGI_ADAPTER_DESC1 desc;
            adapter->GetDesc1(&desc);
            if (desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE)
            {
                // Skip software device
                continue;
            }
            // Choose the adapter with the most VRAM, as a simple heuristic:
            if (desc.DedicatedVideoMemory > maxVRAM)
            {
                maxVRAM = desc.DedicatedVideoMemory;
                hardwareAdapter = adapter;
            }
        }
    }

    // If no hardware adapter found, fallback or fail
    if (!hardwareAdapter)
        return false;

    // Create device
    hr = D3D12CreateDevice(hardwareAdapter.Get(), D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&g_Device));
    if (FAILED(hr))
        return false;

    // 3) Create command queue
    {
        D3D12_COMMAND_QUEUE_DESC queueDesc = {};
        queueDesc.Flags = D3D12_COMMAND_QUEUE_FLAG_NONE;
        queueDesc.Type  = D3D12_COMMAND_LIST_TYPE_DIRECT;
        hr = g_Device->CreateCommandQueue(&queueDesc, IID_PPV_ARGS(&g_CommandQueue));
        if (FAILED(hr))
            return false;
    }

    // 4) Create swap chain
    {
        DXGI_SWAP_CHAIN_DESC1 swapChainDesc = {};
        swapChainDesc.Width       = width;
        swapChainDesc.Height      = height;
        swapChainDesc.Format      = DXGI_FORMAT_R8G8B8A8_UNORM;
        swapChainDesc.SampleDesc.Count = 1;
        swapChainDesc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
        swapChainDesc.BufferCount = FrameCount;
        swapChainDesc.Scaling     = DXGI_SCALING_NONE;
        swapChainDesc.SwapEffect  = DXGI_SWAP_EFFECT_FLIP_DISCARD;

        ComPtr<IDXGISwapChain1> tempSwapChain;
        hr = factory->CreateSwapChainForHwnd(
            g_CommandQueue.Get(),                       // command queue
            static_cast<HWND>(window_handle),           // HWND
            &swapChainDesc,
            nullptr,
            nullptr,
            &tempSwapChain
        );
        if (FAILED(hr))
            return false;

        // This cast to IDXGISwapChain3
        hr = tempSwapChain.As(&g_SwapChain);
        if (FAILED(hr))
            return false;

        g_FrameIndex = g_SwapChain->GetCurrentBackBufferIndex();
    }

    // 5) Create descriptor heap for RTV
    {
        D3D12_DESCRIPTOR_HEAP_DESC rtvHeapDesc = {};
        rtvHeapDesc.NumDescriptors = FrameCount;
        rtvHeapDesc.Type           = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
        rtvHeapDesc.Flags          = D3D12_DESCRIPTOR_HEAP_FLAG_NONE;
        hr = g_Device->CreateDescriptorHeap(&rtvHeapDesc, IID_PPV_ARGS(&g_RTVDescriptorHeap));
        if (FAILED(hr))
            return false;

        g_RTVDescriptorSize = g_Device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);
    }

    // 6) Create frame resources (render target views)
    {
        D3D12_CPU_DESCRIPTOR_HANDLE rtvHandle = g_RTVDescriptorHeap->GetCPUDescriptorHandleForHeapStart();

        for (UINT n = 0; n < FrameCount; n++)
        {
            hr = g_SwapChain->GetBuffer(n, IID_PPV_ARGS(&g_RenderTargets[n]));
            if (FAILED(hr))
                return false;

            g_Device->CreateRenderTargetView(g_RenderTargets[n].Get(), nullptr, rtvHandle);
            rtvHandle.ptr += g_RTVDescriptorSize;

            // Create command allocator
            hr = g_Device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT,
                                                  IID_PPV_ARGS(&g_CommandAllocators[n]));
            if (FAILED(hr))
                return false;
        }
    }

    // 7) Create command list
    {
        hr = g_Device->CreateCommandList(
            0, // node mask
            D3D12_COMMAND_LIST_TYPE_DIRECT,
            g_CommandAllocators[g_FrameIndex].Get(),
            nullptr, // pipeline state, we set later
            IID_PPV_ARGS(&g_CommandList)
        );
        if (FAILED(hr))
            return false;

        // Command list is created in "recording" state, close it for now
        g_CommandList->Close();
    }

    // 8) Create a fence
    {
        hr = g_Device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&g_Fence));
        if (FAILED(hr))
            return false;

        g_FenceValue = 0;
        g_FenceEvent = CreateEvent(nullptr, FALSE, FALSE, nullptr);
        if (!g_FenceEvent)
            return false;
    }

    // 9) Create a root signature (very simple: no inputs)
    {
        // A root signature can be serialized from a descriptor. We'll do the simplest version:
        D3D12_ROOT_SIGNATURE_DESC rsDesc = {};
        rsDesc.Flags = D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT;

        ComPtr<ID3DBlob> sigBlob;
        ComPtr<ID3DBlob> errorBlob;
        HRESULT serializeHR = D3D12SerializeRootSignature(
            &rsDesc, D3D_ROOT_SIGNATURE_VERSION_1, &sigBlob, &errorBlob
        );

        if (FAILED(serializeHR))
            return false;

        hr = g_Device->CreateRootSignature(
            0,
            sigBlob->GetBufferPointer(),
            sigBlob->GetBufferSize(),
            IID_PPV_ARGS(&g_RootSignature)
        );
        if (FAILED(hr))
            return false;
    }

    // 10) Create a pipeline state (VS + PS + input layout)
    {
        // Minimal HLSL source:
        // We'll embed the simplest possible vertex/pixel shaders.  
        // In a real app, you'd compile from .hlsl files with D3DCompile.
        const char* vsSource = R"(
            struct VSInput {
                float3 pos   : POSITION;
                float3 color : COLOR;
            };
            struct PSInput {
                float4 pos   : SV_POSITION;
                float3 color : COLOR;
            };
            PSInput main(VSInput input) {
                PSInput outp;
                outp.pos   = float4(input.pos, 1.0f);
                outp.color = input.color;
                return outp;
            }
        )";

        const char* psSource = R"(
            struct PSInput {
                float4 pos   : SV_POSITION;
                float3 color : COLOR;
            };
            float4 main(PSInput input) : SV_Target {
                return float4(input.color, 1.0f);
            }
        )";

        // Compile them at runtime (requires d3dcompiler.lib).
        ComPtr<ID3DBlob> vsBlob;
        ComPtr<ID3DBlob> psBlob;
        ComPtr<ID3DBlob> errorBlob;

        // Compile vertex shader
        hr = D3DCompile(
            vsSource, strlen(vsSource),
            nullptr, nullptr, nullptr,
            "main", "vs_5_0", 0, 0,
            &vsBlob, &errorBlob
        );
        if (FAILED(hr))
        {
            if (errorBlob) {
                OutputDebugStringA((char*)errorBlob->GetBufferPointer());
            }
            return false;
        }

        // Compile pixel shader
        hr = D3DCompile(
            psSource, strlen(psSource),
            nullptr, nullptr, nullptr,
            "main", "ps_5_0", 0, 0,
            &psBlob, &errorBlob
        );
        if (FAILED(hr))
        {
            if (errorBlob) {
                OutputDebugStringA((char*)errorBlob->GetBufferPointer());
            }
            return false;
        }

        // Create input layout
        D3D12_INPUT_ELEMENT_DESC inputElements[] = {
            { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0,
              D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
            { "COLOR",    0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 12,
              D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
        };

        // Describe the pipeline
        D3D12_GRAPHICS_PIPELINE_STATE_DESC psoDesc = {};
        psoDesc.InputLayout = { inputElements, _countof(inputElements) };
        psoDesc.pRootSignature = g_RootSignature.Get();
        psoDesc.VS = { vsBlob->GetBufferPointer(), vsBlob->GetBufferSize() };
        psoDesc.PS = { psBlob->GetBufferPointer(), psBlob->GetBufferSize() };
        psoDesc.RasterizerState = CD3DX12_RASTERIZER_DESC(D3D12_DEFAULT);
        psoDesc.RasterizerState.CullMode = D3D12_CULL_MODE_NONE;
        psoDesc.BlendState      = CD3DX12_BLEND_DESC(D3D12_DEFAULT);
        psoDesc.DepthStencilState.DepthEnable = FALSE;
        psoDesc.DepthStencilState.StencilEnable = FALSE;
        psoDesc.SampleMask      = UINT_MAX;
        psoDesc.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;

        psoDesc.NumRenderTargets = 1;
        psoDesc.RTVFormats[0]    = DXGI_FORMAT_R8G8B8A8_UNORM;
        psoDesc.SampleDesc.Count = 1;

        hr = g_Device->CreateGraphicsPipelineState(&psoDesc, IID_PPV_ARGS(&g_PipelineState));
        if (FAILED(hr))
            return false;
    }

    // 11) Create a simple vertex buffer for a triangle
    {
        Vertex triangleVerts[3] = {
            //      X,     Y,   Z      R,   G,   B
            { {  0.0f,  0.5f, 0.0f }, { 1.0f, 0.0f, 0.0f } },
            { {  0.5f, -0.5f, 0.0f }, { 0.0f, 1.0f, 0.0f } },
            { { -0.5f, -0.5f, 0.0f }, { 0.0f, 0.0f, 1.0f } },
        };

        const UINT vbSize = sizeof(triangleVerts);

        // Create a default heap resource
        CD3DX12_HEAP_PROPERTIES heapProps(D3D12_HEAP_TYPE_UPLOAD);
        CD3DX12_RESOURCE_DESC   resDesc  = CD3DX12_RESOURCE_DESC::Buffer(vbSize);

        hr = g_Device->CreateCommittedResource(
            &heapProps,
            D3D12_HEAP_FLAG_NONE,
            &resDesc,
            D3D12_RESOURCE_STATE_GENERIC_READ,
            nullptr,
            IID_PPV_ARGS(&g_VertexBuffer)
        );
        if (FAILED(hr))
            return false;

        // Copy the triangle data
        void* mappedMem = nullptr;
        CD3DX12_RANGE readRange(0, 0); // We do not intend to read this on CPU
        g_VertexBuffer->Map(0, &readRange, &mappedMem);
        memcpy(mappedMem, triangleVerts, vbSize);
        g_VertexBuffer->Unmap(0, nullptr);

        // Initialize the vertex buffer view
        g_VertexBufferView.BufferLocation = g_VertexBuffer->GetGPUVirtualAddress();
        g_VertexBufferView.StrideInBytes  = sizeof(Vertex);
        g_VertexBufferView.SizeInBytes    = vbSize;
    }

    // Done!
    return true;
}

//--------------------------------------------------------------------------------------
// Render
//--------------------------------------------------------------------------------------
void render(r64 delta_time) {
    // 1) Wait if the GPU is still working with this frame's command allocator
    g_CommandAllocators[g_FrameIndex]->Reset();
    g_CommandList->Reset(g_CommandAllocators[g_FrameIndex].Get(), g_PipelineState.Get());

    // 2) Set viewport/scissor
    D3D12_VIEWPORT viewport = { 0.0f, 0.0f, 1280.0f, 720.0f, 0.0f, 1.0f };
    D3D12_RECT scissorRect = { 0, 0, (LONG)1280, (LONG)720 };
    // In a real app, update these for your window size

    g_CommandList->RSSetViewports(1, &viewport);
    g_CommandList->RSSetScissorRects(1, &scissorRect);

    // 3) Transition back buffer to render target
    CD3DX12_RESOURCE_BARRIER barrier = CD3DX12_RESOURCE_BARRIER::Transition(
        g_RenderTargets[g_FrameIndex].Get(),
        D3D12_RESOURCE_STATE_PRESENT,
        D3D12_RESOURCE_STATE_RENDER_TARGET
    );
    g_CommandList->ResourceBarrier(1, &barrier);

    // 4) Get the back buffer's RTV
    D3D12_CPU_DESCRIPTOR_HANDLE rtvHandle = 
        g_RTVDescriptorHeap->GetCPUDescriptorHandleForHeapStart();
    rtvHandle.ptr += g_FrameIndex * g_RTVDescriptorSize;

    // 5) Clear RT
    const float clearColor[] = { 0.2f, 0.3f, 0.4f, 1.0f };
    g_CommandList->ClearRenderTargetView(rtvHandle, clearColor, 0, nullptr);

    // 6) Set render target
    g_CommandList->OMSetRenderTargets(1, &rtvHandle, FALSE, nullptr);

    // 7) Set the root signature, IA stuff
    g_CommandList->SetGraphicsRootSignature(g_RootSignature.Get());
    g_CommandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    g_CommandList->IASetVertexBuffers(0, 1, &g_VertexBufferView);

    // 8) Draw
    g_CommandList->DrawInstanced(3, 1, 0, 0);

    // 9) Transition back buffer to present
    barrier = CD3DX12_RESOURCE_BARRIER::Transition(
        g_RenderTargets[g_FrameIndex].Get(),
        D3D12_RESOURCE_STATE_RENDER_TARGET,
        D3D12_RESOURCE_STATE_PRESENT
    );
    g_CommandList->ResourceBarrier(1, &barrier);

    // 10) Close & execute command list
    g_CommandList->Close();
    ID3D12CommandList* commandLists[] = { g_CommandList.Get() };
    g_CommandQueue->ExecuteCommandLists(_countof(commandLists), commandLists);

    // 11) Present
    g_SwapChain->Present(1, 0);

    // 12) Move to next frame
    g_FrameIndex = g_SwapChain->GetCurrentBackBufferIndex();
}

//--------------------------------------------------------------------------------------
// Cleanup
//--------------------------------------------------------------------------------------
void renderer_shutdown() {
    // Make sure GPU finishes all operations
    WaitForGPU();

    CloseHandle(g_FenceEvent);
    g_FenceEvent = nullptr;

    // All ComPtrs will release automatically here, but you can do explicit release if desired
    // e.g. g_Device.Reset(), g_SwapChain.Reset(), etc.
}
