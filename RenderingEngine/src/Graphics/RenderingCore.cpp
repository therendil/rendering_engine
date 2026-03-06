#include "Graphics/RenderingCore.h"
#include "Graphics/DX12/DX12RenderingCore.h"

IRenderingCore* IRenderingCore::CreateRenderer(RHI_TYPE type, HWND hwnd, uint32_t width, uint32_t height)
{
	switch (type)
	{
	case RHI_TYPE::DX12:
		return new DX12RenderingCore (hwnd, width, height);
	case RHI_TYPE::VULKAN:
	case RHI_TYPE::OPENGL:
	default:
		return nullptr;
	}
}
