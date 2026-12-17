#include <fstream>
#include <iostream>
#include <algorithm>
#include <cmath>

#include "spn_image.h"
#include "spn_affine_transform.h"
#include "spn_geom.h"

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "../external/stb/stb_image_write.h"


#define STB_IMAGE_IMPLEMENTATION
#include "../external/stb/stb_image.h"

#define NANOSVG_IMPLEMENTATION
#include "../external/nanosvg/nanosvg.h"

#define NANOSVGRAST_IMPLEMENTATION
#include "../external/nanosvg/nanosvgrast.h"

#include "spn_canvas.h"

namespace spn
{
	Image::Image(unsigned int aWidth, unsigned int aHeight)
	{
		canvas = new Canvas(aWidth, aHeight);
	}

	Image::Image(Canvas* aCanvas)
	{
		canvas = aCanvas;
	}

	Image::Image()
	{
		canvas = nullptr;
	}

	Image::~Image()
	{
		DestroyCanvas();
	}


	void Image::DestroyCanvas()
	{
		if (nullptr != canvas) {
			delete canvas;
			canvas = nullptr;
		}
	}

	Image* Image::Clone()
	{
		Image* newImage = new Image();
		if (nullptr != canvas)
		{
			Canvas* newCanvas = canvas->Clone();
			newImage->SetCanvas(newCanvas);
		}
		return newImage;
	}

	bool Image::CreateSolidColorBlockImage(int width, int height,
		int colorR, int colorG, int colorB, float alpha)
	{
		if (nullptr != canvas) {
			return false;
		}
		canvas = new Canvas(width, height);
		unsigned char* pixels = canvas->GetPixelBuffer();
		int pitch = canvas->GetPitch();
		int colorA = alpha * 255.0;
		for (int y = 0; y < height; ++y) {
			for (int x = 0; x < width; ++x) {
				unsigned char* loc = pixels + pitch * y + x * 4;
				*loc++ = colorB;
				*loc++ = colorG;
				*loc++ = colorR;
				*loc = colorA;

			}
		}
		return true;
	}

	//AI is used for making this function
	bool Image::CreateCheckerImage(int width, int height,
		int tileSize,
		int color1R, int color1G, int color1B,
		int color2R, int color2G, int color2B)
	{
		if (nullptr != canvas) {
			return false;
		}
		canvas = new Canvas(width, height);
		unsigned char* pixels = canvas->GetPixelBuffer();
		int pitch = canvas->GetPitch();

		for (int y = 0; y < height; ++y) {
			for (int x = 0; x < width; ++x) {
				unsigned char* loc = pixels + pitch * y + x * 4;
				bool isColor1 = (((x / tileSize) & 1) == ((y / tileSize) & 1));
				if (isColor1) {
					*loc++ = color1B;
					*loc++ = color1G;
					*loc++ = color1R;
					*loc = 255;
				}
				else {
					*loc++ = color2B;
					*loc++ = color2G;
					*loc++ = color2R;
					*loc = 255;
				}
			}
		}
		return true;
	}

	bool Image::CreateFromSvg(const char* fileName, float dpi)
	{
		if (nullptr != canvas) {
			return false;
		}
		unsigned char* srcloc, * dstloc;
		NSVGimage* image = NULL;
		NSVGrasterizer* rast = NULL;
		unsigned char* img = NULL;
		int w, h, bpp;
		int num_of_pixels;
		int i;
		image = nsvgParseFromFile(fileName, "px", dpi);
		if (image == NULL) {
			std::cout << "nanosvg: Cannot open: " << fileName << "\n";
			return false;
		}
		w = (int)image->width;
		h = (int)image->height;

		rast = nsvgCreateRasterizer();
		if (rast == NULL) {
			std::cout << "nanosvg: Could not init rasterizer\n";
			nsvgDelete(image);
			return false;
		}

		img = (unsigned char*)malloc(w * h * 4);
		if (img == NULL) {
			std::cout << "nanosvg: Could not alloc image buffer.\n";
			nsvgDeleteRasterizer(rast);
			nsvgDelete(image);
			return false;
		}
		nsvgRasterize(rast, image, 0, 0, 1, img, w, h, w * 4);
		canvas = new Canvas(w, h);
		dstloc = canvas->GetPixelBuffer();
		srcloc = img;
		num_of_pixels = canvas->GetNumOfPixels();
		for (i = 0; i < num_of_pixels; ++i) {
			unsigned char r = *srcloc++;
			unsigned char g = *srcloc++;
			unsigned char b = *srcloc++;
			unsigned char a = *srcloc++;
			*dstloc++ = b;
			*dstloc++ = g;
			*dstloc++ = r;
			*dstloc++ = a;
		}
		free(img);
		nsvgDeleteRasterizer(rast);
		nsvgDelete(image);
		return true;
	}

	bool Image::CreateFromPng(const char* fileName)
	{
		if (nullptr != canvas) {
			return false;
		}
		int w, h, bpp;
		int num_of_pixels;
		int i;
		unsigned char* srcloc, * dstloc;
		unsigned char* imgdata_stb = stbi_load(fileName, &w, &h, &bpp, STBI_rgb_alpha);
		if (nullptr == imgdata_stb) {
			return false;
		}
		canvas = new Canvas(w, h);
		dstloc = canvas->GetPixelBuffer();
		srcloc = imgdata_stb;
		num_of_pixels = canvas->GetNumOfPixels();

		unsigned char rgba[4];
		for (i = 0; i < num_of_pixels; ++i) {
			rgba[0] = *srcloc++;
			rgba[1] = *srcloc++;
			rgba[2] = *srcloc++;
			rgba[3] = *srcloc++;
			*dstloc++ = rgba[2];
			*dstloc++ = rgba[1];
			*dstloc++ = rgba[0];
			*dstloc++ = rgba[3];
		}
		stbi_image_free(imgdata_stb);
		return true;
	}

	bool Image::CreateFromPpmRaw(const char* fileName)
	{
		unsigned char buffer[3];
		int width = 0, height = 0, colorDepth = 0;

		std::ifstream file(fileName, std::ios::binary);
		if (!file.is_open()) {
			return false;
		}

		char c;

		file.read((char*)buffer, 3);
		if (!file) {
			return false;
		}
		if (buffer[0] != 'P' || buffer[1] != '6') {
			return false;
		}

		c = file.peek();
		if (c == '#') {
			do {
				file.get(c);
			} while (c != '\n');
		}
		file >> width;
		file >> height;
		file >> colorDepth;

		file.get();


		int numPixels = width * height;
		canvas = new Canvas(width, height);
		unsigned char* dstloc = canvas->GetPixelBuffer();
		unsigned char red, green, blue;
		for (int i = 0; i < numPixels; ++i) {
			file.read((char*)buffer, 3);
			*dstloc = buffer[2];
			++dstloc;
			*dstloc = buffer[1];
			++dstloc;
			*dstloc = buffer[0];
			++dstloc;
			*dstloc = 255;
			++dstloc;
		}
		return true;
	}

	bool Image::CreateFromPpmAscii(const char* fileName)
	{
		return false;
	}

	bool Image::SaveAsPng(const char* fileName)
	{
		Canvas* canvas = GetCanvas();
		int pitch = canvas->GetPitch();
		unsigned char* loc;

		unsigned char* png_data = new unsigned char[canvas->GetPixelDataLength()];
		int  height = canvas->GetHeight();
		int  width = canvas->GetWidth();
		unsigned char* pixels = canvas->GetPixelBuffer();

		int i = 0;
		for (int y = 0; y < height; ++y)
		{
			for (int x = 0; x < width; ++x)
			{
				loc = pixels + pitch * y + x * 4;
				int b = *loc;
				int g = *(loc + 1);
				int r = *(loc + 2);
				int a = *(loc + 3);
				png_data[i] = r;
				png_data[i + 1] = g;
				png_data[i + 2] = b;
				png_data[i + 3] = a;
				i += 4;
			}
		}
		stbi_write_png(fileName, width, height, 4, png_data, pitch);
		delete[] png_data;
		return true;
	}


	// This function is based on the MIT licensed 
	// sourcecode gist authored by Meitar Basson on 2026 
	// Gist:https://gist.github.com/meitarBass/ff224ae087e1ffd3a1b50b74b6721e1a
	// Copyright and License for this function 
	// SPDX-License-Identifier: MIT
	// SPDX-FileCopyrightText: 2026 Meitar Basson
	void Image::SamplePixelBlerp(
		float x, float y,
		unsigned char* srcPixels, int width, int height,
		unsigned char* r, unsigned char* g, unsigned char* b)
	{
		int x0 = (int)floorf(x);
		int y0 = (int)floorf(y);
		int x1 = x0 + 1;
		int y1 = y0 + 1;

		float tx = x - x0;
		float ty = y - y0;
		int ix0 = (int)std::clamp(x0, 0, width - 1);
		int iy0 = (int)std::clamp(y0, 0, height - 1);
		int ix1 = (int)std::clamp(x1, 0, width - 1);
		int iy1 = (int)std::clamp(y1, 0, height - 1);
		int p00i = iy0 * width + ix0;
		float p00b = srcPixels[p00i * 4];
		float p00g = srcPixels[p00i * 4 + 1];
		float p00r = srcPixels[p00i * 4 + 2];

		int p10i = iy0 * width + ix1;
		float p10b = srcPixels[p10i * 4];
		float p10g = srcPixels[p10i * 4 + 1];
		float p10r = srcPixels[p10i * 4 + 2];

		int p01i = iy1 * width + ix0;
		float p01b = srcPixels[p01i * 4];
		float p01g = srcPixels[p01i * 4 + 1];
		float p01r = srcPixels[p01i * 4 + 2];

		int p11i = iy1 * width + ix1;
		float p11b = srcPixels[p11i * 4];
		float p11g = srcPixels[p11i * 4 + 1];
		float p11r = srcPixels[p11i * 4 + 2];
		float topr = lerp(p00r, p10r, tx);
		float topg = lerp(p00g, p10g, tx);
		float topb = lerp(p00b, p10b, tx);
		float bottomr = lerp(p01r, p11r, tx);
		float bottomg = lerp(p01g, p11g, tx);
		float bottomb = lerp(p01b, p11b, tx);
		float finalr = lerp(topr, bottomr, ty);
		float finalg = lerp(topg, bottomg, ty);
		float finalb = lerp(topb, bottomb, ty);
		*b = (unsigned char)(finalb + 0.5f);
		*g = (unsigned char)(finalg + 0.5f);
		*r = (unsigned char)(finalr + 0.5f);
	}

	// This function is based on the MIT licensed 
	// sourcecode gist authored by Meitar Basson on 2026 
	// Gist:https://gist.github.com/meitarBass/ff224ae087e1ffd3a1b50b74b6721e1a
	// Copyright and License for this function 
	// SPDX-License-Identifier: MIT
	// SPDX-FileCopyrightText: 2026 Meitar Basson
	void Image::SamplePixelNearest(float x, float y,
		unsigned char* srcPixels, int width, int height,
		unsigned char* r, unsigned char* g, unsigned char* b)
	{
		int xr = static_cast<int>(std::round(std::clamp(x, 0.0f, width - 1.0f)));
		int yr = static_cast<int>(std::round(std::clamp(y, 0.0f, height - 1.0f)));
		int pixelIndex = yr * width + xr;
		*b = srcPixels[pixelIndex * 4];
		*g = srcPixels[pixelIndex * 4 + 1];
		*r = srcPixels[pixelIndex * 4 + 2];
	}


	// This function is based on the MIT licensed 
	// sourcecode gist authored by Meitar Basson on 2026 
	// Gist:https://gist.github.com/meitarBass/ff224ae087e1ffd3a1b50b74b6721e1a
	// Copyright and License for this function 
	// SPDX-License-Identifier: MIT
	// SPDX-FileCopyrightText: 2026 Meitar Basson
	void Image::Scale(SamplingMethod samplingMethod, Image* destination) {
		void (Image:: * sampler)(
			float, float,
			unsigned char*, int, int,
			unsigned char*, unsigned char*, unsigned char*);
		switch (samplingMethod) {
		case NEAREST:
			sampler = &Image::SamplePixelNearest;
			break;
		case BLERP:
			sampler = &Image::SamplePixelBlerp;
			break;
		default:
			sampler = &Image::SamplePixelNearest;
			break;
		}
		int target_width = destination->GetCanvas()->GetWidth();
		int target_height = destination->GetCanvas()->GetHeight();
		if (target_width <= 0 || target_height <= 0) {
			return;
		}
		unsigned char* srcPix = canvas->GetPixelBuffer();
		unsigned char* dstPix = destination->GetCanvas()->GetPixelBuffer();
		int width = canvas->GetWidth();
		int height = canvas->GetHeight();
		float scale_x = width / static_cast<float>(target_width);
		float scale_y = height / static_cast<float>(target_height);
		for (int y_d = 0; y_d < target_height; y_d++) {
			for (int x_d = 0; x_d < target_width; x_d++) {
				float scaled_x_pos = (x_d + 0.5f) * scale_x - 0.5f;
				float scaled_y_pos = (y_d + 0.5f) * scale_y - 0.5f;
				int destPixelIndex = y_d * target_width + x_d;
				unsigned char r = 0, g = 0, b = 0;
				(this->*sampler)(scaled_x_pos, scaled_y_pos, srcPix, width, height, &r, &g, &b);
				dstPix[destPixelIndex * 4] = b;
				dstPix[destPixelIndex * 4 + 1] = g;
				dstPix[destPixelIndex * 4 + 2] = r;
				dstPix[destPixelIndex * 4 + 3] = 255;
			}
		}

	}
	
	bool ImageAffineTransformer::IsTransformInvertible(AffineTransform<float>& at) {
		return at.IsInvertible();
	}

	Image* ImageAffineTransformer::MakeDestinationImage(
		Image* srcImage,
		spn::Vec2d<float>& origin,
		const AffineTransform<float>& at) {
		//Find Bounds of the destination image by multiplying M with
		//four corner points of the source image and finding the bounding box
		//get source size
		spn::Canvas* srcCvs = srcImage->GetCanvas();
		float srcWt = srcCvs->GetWidth();
		float srcHt = srcCvs->GetHeight();
		//make corners
		spn::Vec3d<float> lt = { 0.0f, 0.0f, 1.0f };
		spn::Vec3d<float> rt = { srcWt, 0.0f, 1.0f };
		spn::Vec3d<float> lb = { 0.0f, srcHt, 1.0f };
		spn::Vec3d<float> rb = { srcWt, srcHt, 1.0f };
		spn::Vec3d<float> corners[4] = {lt,rt,lb,rb};
		//transform corners
		for (int i = 0; i < 4; i++) {
			at.TransformVector(corners[i]);
		}
		//find the bounding box
		spn::Vec3d min = corners[0];
		spn::Vec3d max = corners[0];
		for (int i = 1; i < 4; i++) {
			spn::Vec3d cur = corners[i];
			if (cur.x < min.x) {
				min.x = cur.x;
			}
			if (cur.y < min.y) {
				min.y = cur.y;
			}

			if (cur.x > max.x) {
				max.x = cur.x;
			}
			if (cur.y > max.y) {
				max.y = cur.y;
			}
		}

		//find origin and destination width, height in integer
		int left = static_cast<int>(std::floor(min.x));
		int top = static_cast<int>(std::floor(min.y));
		int right = static_cast<int>(std::ceil(max.x));
		int bottom = static_cast<int>(std::ceil(max.y));
		origin.x = static_cast<float>(left);
		origin.y = static_cast<float>(top);
		int dstWt = right - left;
		int dstHt = bottom - top;

		//make destination image and return it
		spn::Image* image = new spn::Image(dstWt, dstHt);
		return image;
	}

	// This function is based on the MIT licensed 
	// sourcecode gist authored by Meitar Basson on 2026 
	// Gist:https://gist.github.com/meitarBass/ff224ae087e1ffd3a1b50b74b6721e1a
	// Copyright and License for this function 
	// SPDX-License-Identifier: MIT
	// SPDX-FileCopyrightText: 2026 Meitar Basson
	void ImageAffineTransformer::SamplePixelBlerp(
		float x, float y,
		const unsigned char* srcPixels, int width, int height,
		unsigned char* r, unsigned char* g, unsigned char* b)
	{
		int x0 = (int)floorf(x);
		int y0 = (int)floorf(y);
		int x1 = x0 + 1;
		int y1 = y0 + 1;

		float tx = x - x0;
		float ty = y - y0;
		int ix0 = (int)std::clamp(x0, 0, width - 1);
		int iy0 = (int)std::clamp(y0, 0, height - 1);
		int ix1 = (int)std::clamp(x1, 0, width - 1);
		int iy1 = (int)std::clamp(y1, 0, height - 1);
		int p00i = iy0 * width + ix0;
		float p00b = srcPixels[p00i * 4];
		float p00g = srcPixels[p00i * 4 + 1];
		float p00r = srcPixels[p00i * 4 + 2];

		int p10i = iy0 * width + ix1;
		float p10b = srcPixels[p10i * 4];
		float p10g = srcPixels[p10i * 4 + 1];
		float p10r = srcPixels[p10i * 4 + 2];

		int p01i = iy1 * width + ix0;
		float p01b = srcPixels[p01i * 4];
		float p01g = srcPixels[p01i * 4 + 1];
		float p01r = srcPixels[p01i * 4 + 2];

		int p11i = iy1 * width + ix1;
		float p11b = srcPixels[p11i * 4];
		float p11g = srcPixels[p11i * 4 + 1];
		float p11r = srcPixels[p11i * 4 + 2];
		float topr = Lerp(p00r, p10r, tx);
		float topg = Lerp(p00g, p10g, tx);
		float topb = Lerp(p00b, p10b, tx);
		float bottomr = Lerp(p01r, p11r, tx);
		float bottomg = Lerp(p01g, p11g, tx);
		float bottomb = Lerp(p01b, p11b, tx);
		float finalr = Lerp(topr, bottomr, ty);
		float finalg = Lerp(topg, bottomg, ty);
		float finalb = Lerp(topb, bottomb, ty);
		*b = (unsigned char)(finalb + 0.5f);
		*g = (unsigned char)(finalg + 0.5f);
		*r = (unsigned char)(finalr + 0.5f);
	}

	// This function is based on the MIT licensed 
	// sourcecode gist authored by Meitar Basson on 2026 
	// Gist:https://gist.github.com/meitarBass/ff224ae087e1ffd3a1b50b74b6721e1a
	// Copyright and License for this function 
	// SPDX-License-Identifier: MIT
	// SPDX-FileCopyrightText: 2026 Meitar Basson
	void ImageAffineTransformer::SamplePixelNearest(
		float x, float y,
		const unsigned char* srcPixels, int width, int height,
		unsigned char* r, unsigned char* g, unsigned char* b)
	{
		int xr = static_cast<int>(std::round(std::clamp(x, 0.0f, width - 1.0f)));
		int yr = static_cast<int>(std::round(std::clamp(y, 0.0f, height - 1.0f)));
		int pixelIndex = yr * width + xr;
		*b = srcPixels[pixelIndex * 4];
		*g = srcPixels[pixelIndex * 4 + 1];
		*r = srcPixels[pixelIndex * 4 + 2];
	}

	bool ImageAffineTransformer::Transform(Image* srcImage,
		Image* destImage,
		spn::Vec2d<float>& origin,
		AffineTransform<float>& at,
		SamplingMethod samplingMethod) 
	{
		AffineTransform<float> m = at;
		AffineTransform<float> b;
		b.Translate(-origin.x, -origin.y);
		m.PreMultiply(b);
		bool res = m.Invert();
		if (!res) {
			return false;
		}
		void (* sampler)(
			float, float,
			const unsigned char*, int, int,
			unsigned char*, unsigned char*, unsigned char*);
		switch (samplingMethod) {
		case NEAREST:
			sampler = &ImageAffineTransformer::SamplePixelNearest;
			break;
		case BLERP:
			sampler = &ImageAffineTransformer::SamplePixelBlerp;
			break;
		default:
			sampler = &ImageAffineTransformer::SamplePixelNearest;
			break;
		}

		spn::Canvas* srcCvs = srcImage->GetCanvas();
		spn::Canvas* dstCvs = destImage->GetCanvas();

		int target_width = dstCvs->GetWidth();
		int target_height = dstCvs->GetHeight();
		if (target_width <= 0 || target_height <= 0) {
			return false;
		}

		unsigned char* srcPix = srcCvs->GetPixelBuffer();
		unsigned char* dstPix = dstCvs->GetPixelBuffer();
		int width = srcCvs->GetWidth();
		int height = srcCvs->GetHeight();
		if (width <= 0 || height <= 0 ||
			!srcPix || !dstPix) {
			return false;
		}

		std::memset(dstPix, 0, target_width * target_height * 4);
		
		for (int y_d = 0; y_d < target_height; y_d++) {
			for (int x_d = 0; x_d < target_width; x_d++) {
				spn::Vec3d<float> p = {
					static_cast<float>(x_d),
					static_cast<float>(y_d),
					1.0f
				};
				m.TransformVector(p);
				if (p.x < 0.0f || p.y < 0.0f ||
					p.x >= width || p.y >= height) {
					continue;
				}
				int destPixelIndex = y_d * target_width + x_d;
				unsigned char r = 0, g = 0, b = 0;
				(*sampler)(
					p.x, p.y, 
					srcPix, width, height, 
					&r, &g, &b);
				dstPix[destPixelIndex * 4] = b;
				dstPix[destPixelIndex * 4 + 1] = g;
				dstPix[destPixelIndex * 4 + 2] = r;
				dstPix[destPixelIndex * 4 + 3] = 255;
			}
		}
		return true;
	}
}

