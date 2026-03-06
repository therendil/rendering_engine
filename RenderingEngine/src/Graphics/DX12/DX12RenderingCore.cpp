#include "Graphics/DX12/DX12RenderingCore.h"
#include "Graphics/DX12/DX12RenderFactory.h"
#include <d3dx12.h>

DX12RenderingCore::DX12RenderingCore(HWND hwnd, uint32_t width, uint32_t height)
	: _fenceValue(0), _frameFenceValues{}, _fenceEvent(nullptr), _vSync(true)
{
	_tearingSupported = DX12RenderFactory::CheckTearingSupport ();
	_adapter = DX12RenderFactory::GetAdapter (false);
	_device = DX12RenderFactory::CreateDevice (_adapter);
	_commandQueue = DX12RenderFactory::CreateCommandQueue (_device, D3D12_COMMAND_LIST_TYPE_DIRECT);
	_swapChain = DX12RenderFactory::CreateSwapChain (hwnd, _commandQueue, width, height, NUM_FRAMES);
	_currentBackBufferIndex = _swapChain->GetCurrentBackBufferIndex ();
	_descriptorHeap = DX12RenderFactory::CreateDescriptorHeap (_device, D3D12_DESCRIPTOR_HEAP_TYPE_RTV, NUM_FRAMES);
	_descriptorSize = _device->GetDescriptorHandleIncrementSize (D3D12_DESCRIPTOR_HEAP_TYPE_RTV);

	DX12RenderFactory::UpdateRenderTargetViews (_device, _swapChain, _descriptorHeap, _backBuffers, NUM_FRAMES);

	for (UINT i = 0; i < NUM_FRAMES; ++i)
	{
		ThrowIfFailed (_device->CreateCommandAllocator (D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS (&_commandAllocators[i])));
	}

	_commandList = DX12RenderFactory::CreateCommandList (_device, _commandAllocators[_currentBackBufferIndex], D3D12_COMMAND_LIST_TYPE_DIRECT);
	_fence = DX12RenderFactory::CreateFence (_device);
	_fenceEvent = DX12RenderFactory::CreateEventHandle ();
}

DX12RenderingCore::~DX12RenderingCore()
{
	// Ensure all GPU work is done before releasing resources
	DX12RenderFactory::WaitForFenceValue (_fence, _fenceValue, _fenceEvent);
	::CloseHandle (_fenceEvent);
}

void DX12RenderingCore::render()
{
	auto& commandAllocator = _commandAllocators[_currentBackBufferIndex];
	auto& backBuffer = _backBuffers[_currentBackBufferIndex];

	commandAllocator->Reset ();
	_commandList->Reset (commandAllocator.Get (), nullptr);

	// Clear the render target.
	{
		CD3DX12_RESOURCE_BARRIER barrier = CD3DX12_RESOURCE_BARRIER::Transition (
			backBuffer.Get (),
			D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_RENDER_TARGET);

		_commandList->ResourceBarrier (1, &barrier);

		FLOAT clearColor[] = { 0.4f, 0.6f, 0.9f, 1.0f };
		CD3DX12_CPU_DESCRIPTOR_HANDLE rtv (_descriptorHeap->GetCPUDescriptorHandleForHeapStart (),
			_currentBackBufferIndex, _descriptorSize);

		_commandList->ClearRenderTargetView (rtv, clearColor, 0, nullptr);
	}

	// Present
	{
		CD3DX12_RESOURCE_BARRIER barrier = CD3DX12_RESOURCE_BARRIER::Transition (
			backBuffer.Get (),
			D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_PRESENT);
		_commandList->ResourceBarrier (1, &barrier);

		ThrowIfFailed (_commandList->Close ());

		ID3D12CommandList* const commandLists[] = {
			_commandList.Get ()
		};
		_commandQueue->ExecuteCommandLists (_countof (commandLists), commandLists);

		_frameFenceValues[_currentBackBufferIndex] = DX12RenderFactory::Signal (_commandQueue, _fence, _fenceValue);

		UINT syncInterval = _vSync ? 1 : 0;
		UINT presentFlags = _tearingSupported && !_vSync ? DXGI_PRESENT_ALLOW_TEARING : 0;
		ThrowIfFailed (_swapChain->Present (syncInterval, presentFlags));

		_currentBackBufferIndex = _swapChain->GetCurrentBackBufferIndex ();

		DX12RenderFactory::WaitForFenceValue (_fence, _frameFenceValues[_currentBackBufferIndex], _fenceEvent);
	}
}
