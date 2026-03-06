#pragma once
#include "Graphics/RenderingCore.h"
#include <wrl.h>
#include <d3d12.h>
#include <dxgi1_6.h>
#include <d3dcompiler.h>
#include <DirectXMath.h>

class DX12RenderingCore : public IRenderingCore
{
	static constexpr UINT NUM_FRAMES = 3;

	Microsoft::WRL::ComPtr<IDXGIAdapter4> _adapter;
	Microsoft::WRL::ComPtr<ID3D12Device2> _device;
	Microsoft::WRL::ComPtr<ID3D12CommandQueue> _commandQueue;
	Microsoft::WRL::ComPtr<IDXGISwapChain4> _swapChain;
	Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> _descriptorHeap;
	UINT _descriptorSize;
	UINT _currentBackBufferIndex;

	Microsoft::WRL::ComPtr<ID3D12Resource> _backBuffers[NUM_FRAMES];
	Microsoft::WRL::ComPtr<ID3D12CommandAllocator> _commandAllocators[NUM_FRAMES];
	Microsoft::WRL::ComPtr<ID3D12GraphicsCommandList> _commandList;

	Microsoft::WRL::ComPtr<ID3D12Fence> _fence;
	uint64_t _fenceValue;
	uint64_t _frameFenceValues[NUM_FRAMES];
	HANDLE _fenceEvent;

	bool _vSync;
	bool _tearingSupported;

public:
	DX12RenderingCore (HWND hwnd, uint32_t width, uint32_t height);
	~DX12RenderingCore () override;
	void render () override;
};
