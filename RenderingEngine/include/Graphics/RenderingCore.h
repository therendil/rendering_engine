#pragma once
#define WIN32_LEAN_AND_MEAN
#include <Windows.h>

enum class RHI_TYPE
{
	DX12,
	VULKAN,
	OPENGL
};

class IRenderingCore
{
public:
	virtual ~IRenderingCore () = default;
	virtual void render () = 0;

	static IRenderingCore* CreateRenderer (RHI_TYPE type, HWND hwnd, uint32_t width, uint32_t height);
};