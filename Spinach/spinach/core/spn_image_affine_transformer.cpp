#include <algorithm>
#include <cstring>
#include "spn_image_affine_transformer.h"
#include "spn_canvas.h"

namespace spn
{
	bool ImageAffineTransformer::IsTransformInvertible(AffineTransform<float>& at) {
		return at.IsInvertible();
	}

	Image* ImageAffineTransformer::MakeDestinationImage(
		Image* srcImage,
		Vec2d<float>& origin,
		const AffineTransform<float>& at) {
		//Find Bounds of the destination image by multiplying M with
		//four corner points of the source image and finding the bounding box
		//get source size
		Canvas* srcCvs = srcImage->GetCanvas();
		float srcWt = static_cast<float>(srcCvs->GetWidth());
		float srcHt = static_cast<float>(srcCvs->GetHeight());
		//make corners
		Vec3d<float> lt = { 0.0f, 0.0f, 1.0f };
		Vec3d<float> rt = { srcWt, 0.0f, 1.0f };
		Vec3d<float> lb = { 0.0f, srcHt, 1.0f };
		Vec3d<float> rb = { srcWt, srcHt, 1.0f };
		Vec3d<float> corners[4] = {lt,rt,lb,rb};
		//transform corners
		for (int i = 0; i < 4; i++) {
			at.TransformVector(corners[i]);
		}
		//find the bounding box
		Vec3d min = corners[0];
		Vec3d max = corners[0];
		for (int i = 1; i < 4; i++) {
			Vec3d cur = corners[i];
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
		Image* image = new Image(dstWt, dstHt);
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
		Vec2d<float>& origin,
		AffineTransform<float>& at,
		SamplingMethod samplingMethod) 
	{
		AffineTransform<float> m = at;
		AffineTransform<float> b;
		b.SetTranslation(-origin.x, -origin.y);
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

		Canvas* srcCvs = srcImage->GetCanvas();
		Canvas* dstCvs = destImage->GetCanvas();

		int target_width = dstCvs->GetWidth();
		int target_height = dstCvs->GetHeight();
		if (target_width <= 0 || target_height <= 0) {
			return false;
		}

		const unsigned char* srcPix = srcCvs->GetPixelBuffer();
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
				Vec3d<float> p = {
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

	Image* ImageAffineTransformer::ApplyTransform(
		Image* img,
		AffineTransform<float>& xform,
		Vec2d<float>& origin,
		SamplingMethod samplingMethod
	) {
		if (!xform.IsInvertible()) {
			return nullptr;
		}
		Image* destImage =
			ImageAffineTransformer::MakeDestinationImage(
				img, origin, xform);
		if (!Transform(img, destImage, origin, xform, samplingMethod))
		{
			delete destImage;
			return nullptr;
		}
		return destImage;
	}

	Image* ImageAffineTransformer::ApplySRT(
		Image* img,
		float tx, float ty,
		float angle, float scaleFactor,
		Vec2d<float>& origin,
		SamplingMethod samplingMethod)
	{
		AffineTransform<float> xform;
		
		xform
			.ThenTranslate(tx, ty)
			.ThenRotate(ToRadians(angle))
			.ThenScale(scaleFactor, scaleFactor);

		return ApplyTransform(img, xform, origin, samplingMethod);
	}

	Image* ImageAffineTransformer::ApplyScale(
		Image* img,
		float scaleFactor,
		Vec2d<float>& origin,
		SamplingMethod samplingMethod
	) {
		AffineTransform<float> xform;
		xform.SetScale(scaleFactor, scaleFactor);
		return ApplyTransform(img, xform, origin, samplingMethod);
	}

	Image* ImageAffineTransformer::ApplyRotation(
		Image* img,
		float angle,
		Vec2d<float>& origin,
		SamplingMethod samplingMethod
	) {
		AffineTransform<float> xform;
		xform.SetRotation(ToRadians(angle));
		return ApplyTransform(img, xform, origin, samplingMethod);
	}

	Image* ImageAffineTransformer::ApplyPivotRotation(
		Image* img,
		float angle,
		Vec2d<float>& pivot,
		Vec2d<float>& origin,
		SamplingMethod samplingMethod
	) {
		AffineTransform<float> xform;
		xform.ThenTranslate(pivot.x, pivot.y);
		xform.ThenRotate(ToRadians(angle));
		xform.ThenTranslate(-pivot.x, -pivot.y);
		return ApplyTransform(img, xform, origin, samplingMethod);
	}

	Image* ImageAffineTransformer::ApplyTranslation(
		Image* img,
		float tx, float ty,
		Vec2d<float>& origin,
		SamplingMethod samplingMethod
	) {
		AffineTransform<float> xform;
		xform.SetTranslation(tx, ty);
		return ApplyTransform(img, xform, origin, samplingMethod);
	}

	Image* ImageAffineTransformer::ApplyHorizontalShear(
		Image* img,
		float shx,
		Vec2d<float>& origin,
		SamplingMethod samplingMethod) {

		AffineTransform<float> xform;
		xform.SetHorizontalShear(shx);
		return ApplyTransform(img, xform, origin, samplingMethod);
	}

	Image* ImageAffineTransformer::ApplyVerticalShear(
		Image* img,
		float shy,
		Vec2d<float>& origin,
		SamplingMethod samplingMethod) {
		AffineTransform<float> xform;
		xform.SetVerticalShear(shy);
		return ApplyTransform(img, xform, origin, samplingMethod);
	}

}