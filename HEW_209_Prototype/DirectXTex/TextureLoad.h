#ifndef __TEXTURE_LOAD_H__
#define __TEXTURE_LOAD_H__

#include "DirectXTex/DirectXTex.h"

// Release版（64bit）のDirectXTexとの互換性対応
#if !defined(_DEBUG) && defined(_WIN64)

namespace DirectX
{
	// TGA読み込み時のフラグ
	enum TGA_FLAGS : uint32_t
	{
		TGA_FLAGS_NONE = 0
	};

	// 新しいDirectXTexのTGA読み込み関数
	HRESULT __cdecl LoadFromTGAFile(
		const wchar_t* szFile,
		TGA_FLAGS flags,
		TexMetadata* metadata,
		ScratchImage& image
	) noexcept;
}

#endif

#ifdef _X86_
#ifdef _DEBUG
#pragma comment(lib, "DirectXTex/Win32/Debug/DirectXTex.lib")
#else
#pragma comment(lib, "DirectXTex/Win32/Release/DirectXTex.lib")
#endif
#else
#ifdef _DEBUG
#pragma comment(lib, "DirectXTex/x64/Debug/DirectXTex.lib")
#else
#pragma comment(lib, "DirectXTex/x64/Release/DirectXTex.lib")
#endif
#endif

inline HRESULT LoadTextureFromFile(
	ID3D11Device* pDevice,
	const char* pszFileName, ID3D11ShaderResourceView** ppTexture)
{
	HRESULT hr;
	DirectX::TexMetadata mdata;
	DirectX::ScratchImage image;
	wchar_t wPath[MAX_PATH];
	size_t wLen = 0;

	MultiByteToWideChar(0, 0, pszFileName, -1, wPath, MAX_PATH);
	if (strstr(pszFileName, ".tga"))
	{
#if !defined(_DEBUG) && defined(_WIN64)

		// Release / x64：新しいDirectXTexを使用
		hr = DirectX::LoadFromTGAFile(
			wPath,
			DirectX::TGA_FLAGS_NONE,
			&mdata,
			image
		);

#else

		// Debug・Win32：従来のDirectXTexを使用
		hr = DirectX::LoadFromTGAFile(
			wPath,
			&mdata,
			image
		);

#endif
	}
	else
	{
		hr = DirectX::LoadFromWICFile(wPath, DirectX::WIC_FLAGS::WIC_FLAGS_IGNORE_SRGB, &mdata, image);
	}
	if (FAILED(hr)) {
		return hr;
	}

	hr = CreateShaderResourceView(
		pDevice,
		image.GetImages(), image.GetImageCount(),
		mdata, ppTexture);

	return hr;
}

#endif // __TEXTURE_LOAD_H__