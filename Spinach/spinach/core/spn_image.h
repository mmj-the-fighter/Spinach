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
}


#endif 
