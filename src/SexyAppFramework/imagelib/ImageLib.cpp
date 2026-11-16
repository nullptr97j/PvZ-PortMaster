/*
 * Portions of this file are based on the PopCap Games Framework
 * Copyright (C) 2005-2009 PopCap Games, Inc.
 *
 * Copyright (C) 2026 Zhou Qiankang <wszqkzqk@qq.com>
 *
 * SPDX-License-Identifier: LGPL-3.0-or-later AND LicenseRef-PopCap
 *
 * This file is part of PvZ-Portable.
 *
 * PvZ-Portable is free software: you can redistribute it and/or modify
 * it under the terms of the GNU Lesser General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * PvZ-Portable is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public License
 * along with PvZ-Portable. If not, see <https://www.gnu.org/licenses/>.
 */

#define XMD_H

#include "Common.h"
#include "ImageLib.h"
#include <math.h>
#include <algorithm>
#include <array>
#include <cctype>
#include <string_view>
#include <mutex>
#include <unordered_set>
#include <unordered_map>
#include <bit> // For std::endian
#include "paklib/PakInterface.h"

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#define IMG_DOWNSCALE 1

using namespace ImageLib;
using namespace std::string_view_literals;

static stbi_io_callbacks PFileCallbacks();

Image::Image()
{
	mWidth = 0;
	mHeight = 0;
	mBits = nullptr;
	mStbLoaded = false;
}

Image::~Image()
{
	if (mStbLoaded) {
		stbi_image_free(mBits); // ✅ FIX: Properly free stb_image allocated memory!
		return;
	}
	delete[] mBits;
}

int Image::GetWidth()
{
	return mWidth;
}

int Image::GetHeight()
{
	return mHeight;
}

uint32_t* Image::GetBits()
{
	return mBits;
}

static void swizzle_pixels(uint32_t* aBits, size_t totalPixels) {
	// Apply the fast, in-place color swizzle loop to the streamed data (RGBA -> BGRA)
	if constexpr (std::endian::native == std::endian::little)
	{
		for (size_t i = 0; i < totalPixels; ++i)
		{
			uint32_t pixel = aBits[i];
			uint32_t r = (pixel & 0x000000FF);
			uint32_t g = (pixel & 0x0000FF00);
			uint32_t b = (pixel & 0x00FF0000);
			uint32_t a = (pixel & 0xFF000000);

			aBits[i] = a | (r << 16) | g | (b >> 16);
		}
	}
}

Image* ImageLib::GetImageFromMemory(const unsigned char* rawData, int dataLength)
{
	int width = 0;
	int height = 0;
	int components = 0;
	
	unsigned char* pixelData = stbi_load_from_memory(
		rawData, 
		dataLength, 
		&width, &height, &components, 
		4 // Request 4 channels (RGBA)
	);

	if (pixelData == nullptr)
		return nullptr;

	uint32_t* aBits = reinterpret_cast<uint32_t*>(pixelData);
	size_t totalPixels = static_cast<size_t>(width) * height;
	swizzle_pixels(aBits, totalPixels);

	Image* anImage = new Image();
	anImage->mWidth = width;
	anImage->mHeight = height;
	anImage->mBits = aBits;
	anImage->mStbLoaded = true;

	return anImage;
}

Image* GetImageFromSTB(const std::string& theFileName)
{
	PFILE* fp = p_fopen(theFileName.c_str(), "rb");
	if (fp == nullptr)
		return nullptr;

	stbi_io_callbacks io_callbacks = PFileCallbacks();

	int width = 0, height = 0, components = 0;
	
	unsigned char* pixelData = stbi_load_from_callbacks(
		&io_callbacks, fp, 
		&width, &height, &components, 4
	);

	p_fclose(fp);

	if (pixelData == nullptr)
		return nullptr;

	uint32_t* aBits = reinterpret_cast<uint32_t*>(pixelData);
	size_t totalPixels = static_cast<size_t>(width) * height;

	swizzle_pixels(aBits, totalPixels);

	Image* anImage = new Image();
	anImage->mWidth = width;
	anImage->mHeight = height;
	anImage->mBits = aBits;
	anImage->mStbLoaded = true;

	return anImage;
}

Image* GetPNGImage(const std::string& theFileName) { return GetImageFromSTB(theFileName); }
Image* GetTGAImage(const std::string& theFileName) { return GetImageFromSTB(theFileName); }
Image* GetGIFImage(const std::string& theFileName) { return GetImageFromSTB(theFileName); }
Image* GetJPEGImage(const std::string& theFileName) { return GetImageFromSTB(theFileName); }

int ImageLib::gAlphaComposeColor = 0xFFFFFF;
bool ImageLib::gAutoLoadAlpha = true;
bool ImageLib::gIgnoreJPEG2000Alpha = true;

static unsigned char Sample(int w, int h, const unsigned char *pData, int u, int v, int Offset, int ScaleW, int ScaleH, int Bpp)
{
	int Value = 0;
	for(int x = 0; x < ScaleW; x++)
		for(int y = 0; y < ScaleH; y++)
			Value += pData[((v+y)*w+(u+x))*Bpp+Offset];
	return Value/(ScaleW*ScaleH);
}

static unsigned char *Rescale(int Width, int Height, int NewWidth, int NewHeight, const unsigned char *pData)
{
	unsigned char *pTmpData;
	int ScaleW = Width/NewWidth;
	int ScaleH = Height/NewHeight;
	int Bpp = 4;

	pTmpData = new unsigned char[NewWidth*NewHeight*Bpp];

	int c = 0;
	for(int y = 0; y < NewHeight; y++)
		for(int x = 0; x < NewWidth; x++, c++)
		{
			pTmpData[c*Bpp] = Sample(Width, Height, pData, x*ScaleW, y*ScaleH, 0, ScaleW, ScaleH, Bpp);
			pTmpData[c*Bpp+1] = Sample(Width, Height, pData, x*ScaleW, y*ScaleH, 1, ScaleW, ScaleH, Bpp);
			pTmpData[c*Bpp+2] = Sample(Width, Height, pData, x*ScaleW, y*ScaleH, 2, ScaleW, ScaleH, Bpp);
			if(Bpp == 4)
				pTmpData[c*Bpp+3] = Sample(Width, Height, pData, x*ScaleW, y*ScaleH, 3, ScaleW, ScaleH, Bpp);
		}

	return pTmpData;
}

using ImageLoader = Image* (*)(const std::string&);
using ImageExtEntry = std::pair<std::string_view, ImageLoader>;
static constexpr std::array<ImageExtEntry, 4> kImageExts = {
	ImageExtEntry{ ".png"sv, GetPNGImage },
	ImageExtEntry{ ".jpg"sv, GetJPEGImage },
	ImageExtEntry{ ".gif"sv, GetGIFImage },
	ImageExtEntry{ ".tga"sv, GetTGAImage },
};

static bool EqualsIgnoreCase(std::string_view theLeft, std::string_view theRight)
{
	if (theLeft.size() != theRight.size())
		return false;

	for (size_t i = 0; i < theLeft.size(); i++)
	{
		const unsigned char aLeftChar = static_cast<unsigned char>(theLeft[i]);
		const unsigned char aRightChar = static_cast<unsigned char>(theRight[i]);
		if (std::tolower(aLeftChar) != std::tolower(aRightChar))
			return false;
	}

	return true;
}

static std::mutex gMissingDirMutex;
static std::unordered_set<std::string> gMissingDirCache;

static bool CheckSinglePath(std::string_view thePath)
{
	if (thePath.empty())
		return false;

	if (gPakInterface)
	{
		if (gPakInterface->mPakRecordMap.contains(PakInterface::NormalizePakPath(thePath)))
			return true;
	}

	const std::string aPathString(thePath);
	if (!Sexy::IsPathRooted(aPathString))
	{
		const auto& aResourceBase = Sexy::GetResourceFolder();
		if (!aResourceBase.empty())
		{
			const std::string aDir = Sexy::GetFileDir(aPathString);
			if (!aDir.empty())
			{
				std::scoped_lock lock(gMissingDirMutex);
				if (gMissingDirCache.contains(aDir))
					return false;
			}

			if (Sexy::FileExists(Sexy::GetResourcePath(aPathString)))
				return true;

			if (!aDir.empty())
			{
				if (!Sexy::FileExists(Sexy::GetResourcePath(aDir)))
				{
					std::scoped_lock lock(gMissingDirMutex);
					gMissingDirCache.insert(aDir);
				}
			}

			return false;
		}
	}

	return Sexy::FileExists(aPathString);
}

static bool FastFileExists(std::string_view thePath)
{
	if (thePath.empty())
		return false;

	const auto aFilePath = Sexy::PathFromU8(thePath);
	if (aFilePath.has_extension())
		return CheckSinglePath(thePath);

	std::string aCandidate(thePath);
	const auto aBaseLen = aCandidate.size();
	for (const auto& [aExt, _] : kImageExts)
	{
		aCandidate.resize(aBaseLen);
		aCandidate.append(aExt);
		if (CheckSinglePath(aCandidate))
			return true;
	}

	return false;
}

static Image* TryLoadByExt(const std::string& theBaseName, std::string_view theExt)
{
	for (const auto& [aKnownExt, aLoader] : kImageExts)
	{
		if (theExt.empty() || EqualsIgnoreCase(theExt, aKnownExt))
		{
			if (Image* aImage = aLoader(theBaseName + std::string(aKnownExt)))
				return aImage;
		}
	}
	return nullptr;
}

static void ComposeAlpha(Image* theImage, Image* theAlphaImage)
{
	if (theImage->mWidth != theAlphaImage->mWidth ||
		theImage->mHeight != theAlphaImage->mHeight)
		return;

	uint32_t* aDstBits = theImage->mBits;
	const uint32_t* aSrcBits = theAlphaImage->mBits;
	const int aSize = theImage->mWidth * theImage->mHeight;

	for (int i = 0; i < aSize; i++)
		aDstBits[i] = (aDstBits[i] & 0x00FFFFFF) | ((aSrcBits[i] & 0xFF) << 24);
}

static void ApplyAlphaAsImage(Image* theImage, uint32_t theBaseColor)
{
	uint32_t* aBits = theImage->mBits;
	const int aSize = theImage->mWidth * theImage->mHeight;

	for (int i = 0; i < aSize; i++)
		aBits[i] = theBaseColor | ((aBits[i] & 0xFF) << 24);
}

struct MemoryBufferEntry {
	const unsigned char* data;
	int length;
};

static std::unordered_map<std::string, MemoryBufferEntry> gMemoryImageRegistry;

void ImageLib::RegisterMemoryImage(const std::string& theName, const unsigned char* theData, int theLength) {
	gMemoryImageRegistry[theName] = {theData, theLength};
}

Image* ImageLib::GetImage(const std::string& theFilename, bool lookForAlphaImage)
{
	// MEMORY IMAGE INTERCEPT GATE
	std::string_view prefix = "MEMORY://";
	if (theFilename.rfind(prefix, 0) == 0) 
	{
		std::string keyName = theFilename.substr(prefix.length());
		auto it = gMemoryImageRegistry.find(keyName);
		if (it == gMemoryImageRegistry.end())
		{
			return nullptr;
		}

		Image* anImage = GetImageFromMemory(it->second.data, it->second.length);

#if IMG_DOWNSCALE != 1
		if (anImage)
		{
			const int aNewWidth = anImage->mWidth / IMG_DOWNSCALE;
			const int aNewHeight = anImage->mHeight / IMG_DOWNSCALE;
			if (aNewWidth > 0 && aNewHeight > 0)
			{
				auto* aNewData = Rescale(anImage->mWidth, anImage->mHeight, aNewWidth, aNewHeight, (unsigned char*)anImage->mBits);
				
				stbi_image_free(anImage->mBits); // ✅ FIX: Free old stb buffer before reassigning
				
				anImage->mBits = (uint32_t*)aNewData;
				anImage->mWidth = aNewWidth;
				anImage->mHeight = aNewHeight;
				anImage->mStbLoaded = false; // Now managed by new[]
			}
		}
#endif
		return anImage;
	}

	// STANDARD DISK / ARCHIVE DECODING PATHWAY
	if (!gAutoLoadAlpha)
		lookForAlphaImage = false;

	const auto aLastSlashPos = theFilename.rfind('/');
	const auto aLastDotPos = theFilename.rfind('.');

	std::string_view anExt;
	std::string aFilename;

	if (aLastDotPos != std::string::npos &&
		(aLastSlashPos == std::string::npos || aLastDotPos > aLastSlashPos))
	{
		anExt = std::string_view(theFilename).substr(aLastDotPos);
		aFilename = theFilename.substr(0, aLastDotPos);
	}
	else
	{
		aFilename = theFilename;
	}

	Image* anImage = TryLoadByExt(aFilename, anExt);

#if IMG_DOWNSCALE != 1
	if (anImage)
	{
		const int aNewWidth = anImage->mWidth / IMG_DOWNSCALE;
		const int aNewHeight = anImage->mHeight / IMG_DOWNSCALE;
		if (aNewWidth > 0 && aNewHeight > 0)
		{
			auto* aNewData = Rescale(anImage->mWidth, anImage->mHeight, aNewWidth, aNewHeight, (unsigned char*)anImage->mBits);
			
			if (anImage->mStbLoaded) {
				stbi_image_free(anImage->mBits);
			} else {
				delete[] anImage->mBits;
			}
			
			anImage->mBits = (uint32_t*)aNewData;
			anImage->mWidth = aNewWidth;
			anImage->mHeight = aNewHeight;
			anImage->mStbLoaded = false;
		}
	}
#endif

	Image* anAlphaImage = nullptr;
	if (lookForAlphaImage)
	{
		const auto slashEnd = (aLastSlashPos != std::string::npos) ? aLastSlashPos + 1 : 0;
		const std::string alphaPath1 = theFilename.substr(0, slashEnd) + "_" +
			theFilename.substr(slashEnd);

		if (FastFileExists(alphaPath1))
			anAlphaImage = GetImage(alphaPath1, false);

		if (!anAlphaImage)
		{
			const std::string alphaPath2 = theFilename + "_";
			if (FastFileExists(alphaPath2))
				anAlphaImage = GetImage(alphaPath2, false);
		}
	}

	if (anAlphaImage)
	{
		if (anImage)
		{
			ComposeAlpha(anImage, anAlphaImage);
			delete anAlphaImage;
		}
		else
		{
			anImage = anAlphaImage;
			ApplyAlphaAsImage(anImage, static_cast<uint32_t>(gAlphaComposeColor));
		}
	}

	return anImage;
}

static int CallbackPakRead(void* user, char* data, int size)
{
	PFILE* fp = static_cast<PFILE*>(user);
	return static_cast<int>(p_fread(data, 1, size, fp));
}

static void CallbackPakSkip(void* user, int n)
{
	PFILE* fp = static_cast<PFILE*>(user);
	p_fseek(fp, n, SEEK_CUR);
}

static int CallbackPakEof(void* user)
{
	PFILE* fp = static_cast<PFILE*>(user);
	return p_feof(fp);
}

static stbi_io_callbacks PFileCallbacks() {
	stbi_io_callbacks io_callbacks;
	io_callbacks.read = CallbackPakRead;
	io_callbacks.skip = CallbackPakSkip;
	io_callbacks.eof  = CallbackPakEof;
	return io_callbacks;
}