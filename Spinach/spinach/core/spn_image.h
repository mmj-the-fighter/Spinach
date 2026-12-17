#ifndef SPN_IMAGE_H
#define SPN_IMAGE_H

#include "spn_geom.h"

namespace spn
{
	class Canvas;
	
	template<typename T>
	class AffineTransform;

	enum SamplingMethod {
		NEAREST,
		BLERP
	};

	
	class Image
	{
	public:
		Image(unsigned int aWidth, unsigned int aHeight);
		Image(Canvas* aCanvas);
		Image();
		~Image();
		bool CreateSolidColorBlockImage(int width, int height,
			int colorR, int colorG, int colorB, float alpha);
		bool CreateCheckerImage(int width, int height, 
			int tileSize, 
			int color1R, int color1G, int color1B, 
			int color2R, int color2G, int color2B);
		bool CreateFromSvg(const char* fileName, float dpi);
		bool CreateFromPng(const char* fileName);
		bool CreateFromPpmRaw(const char* fileName);
		bool CreateFromPpmAscii(const char* fileName);
		bool SaveAsPng(const char* fileName);
		void Scale(SamplingMethod samplingMethod, Image* dstImage);
		

		inline Canvas* GetCanvas() {
			return canvas;
		}
		inline void SetCanvas(Canvas *aCanvas) {
			canvas = aCanvas;
		}
		Image* Clone();
	private:
		Canvas *canvas;
		inline float lerp(float s, float e, float t) {
			return s + t * (e - s);
		}
		
		void DestroyCanvas();
		void SamplePixelBlerp(float x, float y,
			unsigned char* pixels, int w, int h,
			unsigned char* r, unsigned char* g, unsigned char* b);
		void SamplePixelNearest(float x, float y,
			unsigned char* pixels, int w, int h,
			unsigned char* r, unsigned char* g, unsigned char* b);
	};

	class ImageAffineTransformer
	{
	public:
		static bool IsTransformInvertible(AffineTransform<float>& at);
		static Image* MakeDestinationImage(
			Image* srcImage,
			spn::Vec2d<float>& origin, 
			const AffineTransform<float>& at);
		static bool Transform(Image* srcImage, 
			Image* destImage, 
			spn::Vec2d<float>& origin,
			AffineTransform<float>& at,
			SamplingMethod samplingMethdod);

	private:
		static void SamplePixelBlerp(
			float x, float y,
			const unsigned char* pixels, int w, int h,
			unsigned char* r, unsigned char* g, unsigned char* b);
		static void SamplePixelNearest(
			float x, float y,
			const unsigned char* pixels, int w, int h,
			unsigned char* r, unsigned char* g, unsigned char* b);
		static float Lerp(float s, float e, float t) {
			return s + t * (e - s);
		}
	};

}


/*
TODO:
AffineTransform Pipeline

1. Make the required transformation matrix that tranforms source image
coordinates to desination image coordinates. Let it be M.

2. Find Bounds of the destination image by multiplying M with
 four corner points of the source image and finding the bounding box.

3. Make the translation matrix inverse that undoes the shifting of
source image. Let it be B

4. PreMultiply it with M to get M'
ie., M' = B * M

5. Find the inverse of M'. Let it be M'Inverse.
If the inverse can't be found, exit

4. Iterate destination pixel coordinates Loop Begin

5. Source Pixel coordinate  = M'Inverse * Destination Pixel coordinate

6. Sample Source Pixel coordinate (Nearest or Blerp)

7. Discard further processing if Sampled Source Pixel coordinate is
 invalid and copy black pixel to destination pixel coordinate.

8. Copy pixel components at sampled source pixel coordinate
 to destination pixel coordinate

9 Loop End

APIs
---
AffineTransform Class
=======================
AffineTransform.Translate(tx,ty)
AffineTransform.Rotate(theta)
AffineTransform.Scale(sx,sy)
AffineTransform.HoriznotalShear(sh)
AffineTransform.VerticalShear(sv)
AffineTransform.PostMultiply(T xform)
AffineTransform.PreMultiply(T xform)
AffineTransform AffineTransform.operator*(T a)
AffineTransform.Inverse

Image class
============
Image.Translate
Image.Rotate
Image.Scale
Image.HorizontalShear
Image.VerticalShear
Image.ApplyTransform
Image.SetSamplingMethod(Nearest or Blerp)

*/

#endif 
