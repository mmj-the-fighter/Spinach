#ifndef SPN_CANVAS_H
#define SPN_CANVAS_H
#include <vector>
#include "../common/spn_common_defs.h"
#include "spn_geom.h"

namespace spn 
{
	class Image;
	class RFont;

	class Canvas
	{
	public:
		Canvas(unsigned int aWidth, unsigned int aHeight);
		~Canvas();
		void ReserveFloodFillStack(size_t size = 0);
		void FillAnything();
		void Clear();
		void ClearWithColor(unsigned char red, unsigned char green, unsigned char blue);
		void SetClippingRectangle(int left, int top, int widht, int height);
		inline bool IsOutsideBounds(int x, int y) {
			return x < 0 || y < 0 ||
				static_cast<unsigned int>(x) >= width ||
				static_cast<unsigned int>(y) >= height;
		}

		inline bool IsInsideBounds(int x, int y) {
			return x >= 0 && y >= 0 &&
				static_cast<unsigned int>(x) < width &&
				static_cast<unsigned int>(y) < height;
		}
		void DrawLine(int x0, int y0, int x1, int y1);
		void DrawDashedLine(int x0, int y0, int x1, int y1);
		void DrawVLine(int x, int y0, int y1);
		void DrawHLine(int y, int x0, int x1);
		void DrawDashedVLine(int x, int y0, int y1);
		void DrawDashedHLine(int y, int x0, int x1);
		void SetStrokeRadius(float radius) {
			strokeRadius = radius;
			strokeRadiusSquared = radius * radius;
		}
		void DrawDot(int x, int y);
		void DrawStroke(int x0, int y0, int x1, int y1);

		inline int ClampCoordinate(int value, unsigned int limit) {
			if (value < 0) return 0;
			if (static_cast<unsigned int>(value) >= limit)
				return static_cast<int>(limit - 1);
			return value;
		}
		
		inline void ClipLineNaive(int& x0, int& y0, int& x1, int& y1) {
			x0 = ClampCoordinate(x0, width);
			y0 = ClampCoordinate(y0, height);
			x1 = ClampCoordinate(x1, width);
			y1 = ClampCoordinate(y1, height);
		}

		void DrawRectangle(int left, int top, int right, int bottom);
		void DrawDashedRectangle(int left, int top, int right, int bottom);
		void DrawFilledRectangle(int left, int top, int right, int bottom);
		void DrawImage(Image* image, int x, int y);
		void DrawSubImage(Image* image, int x, int y,
			int tileStartX, int tileStartY,
			int tileWidth, int tileHeight
			);
		void DrawSubImage(Image* image, int x, int y, spn::Rect& sr);
		void DrawImageChromaKeyed(Image* image, 
			int x, int y, 
			int chromaR, int chromaG, int chromaB);
		void DrawSubImageChromaKeyed(Image* image,
			int x, int y,
			int tileStartX, int tileStartY,
			int tileWidth, int tileHeight,
			int chromaR, int chromaG, int chromaB
		);
		void DrawChar(char c, int x, int y);
		void GetCharDisplaySize(char c, float& w, float& h);
		void DrawCString(const char* text, int x, int y);
		void DrawCStringInRange(const char* text, int startIndex, int endIndex, int x, int y);
		void GetCStringDisplaySize(const char* text, float& w, float& h);
		void GetCStringDisplaySizeInRange(const char* text, int start, int end, float& w, float& h);

		void FlipHorizontally();
		void FlipVertically();
		void SetAlpha(float alpha);
		void FloodFillR(
			int x,
			int y,
			unsigned int targetColor,
			unsigned int replacementColor
		);
		void FloodFillNr(
			int x,
			int y,
			unsigned int targetColor,
			unsigned int replacementColor
		);
		inline void SetPixel(int x, int y, int r, int g, int b) {
			unsigned char* dstLoc = pixBuffer + pitch * y + x * channels;
			*dstLoc++ = b;
			*dstLoc++ = g;
			*dstLoc++ = r;
			*dstLoc = 255;
		}
		inline void SetPixelWithPrimaryColor(int x, int y) {
			if (x < 0 || y < 0 ||
				static_cast<unsigned int>(x) >= width ||
				static_cast<unsigned int>(y) >= height) {
				return;
			}
			unsigned char* dstLoc = pixBuffer + pitch * y + x * channels;
			*dstLoc++ = primaryColorB;
			*dstLoc++ = primaryColorG;
			*dstLoc++ = primaryColorR;
			*dstLoc = 255;
		}

		inline void SetPrimaryColor(int r, int g, int b) {
			primaryColorR = r;
			primaryColorG = g;
			primaryColorB = b;
		}

		inline void SetClearColor(int r, int g, int b) {
			clearColorR = r;
			clearColorG = g;
			clearColorB = b;
		}

		inline unsigned int GetWidth() {
			return width;
		}

		inline unsigned int GetHeight() {
			return height;
		}

		inline unsigned int GetChannels() {
			return channels;
		}

		inline unsigned int GetPitch() {
			return pitch;
		}

		inline unsigned int GetNumOfPixels() {
			return numOfPixels;
		}

		inline unsigned int GetPixelDataLength() {
			return pixelDataLength;
		}

		inline float GetLastFrameTime() {
			return lastFrameTime;
		}

		inline void SetLastFrameTime(float aLastFrameTime) {
			lastFrameTime = aLastFrameTime;
		}


		unsigned char * GetPixelBuffer() {
			return pixBuffer;
		}
		Canvas * Clone();
		
		inline void SetFont(RFont* pRFont) {
			font = pRFont;
		}

		inline RFont* GetFont() {
			return font;
		}

		inline float GetAspectRatio() {
			return aspectRatio;
		}

		inline void EnableAlphaBlending(bool flag) {
			isAlphaBlendingEnabled = flag;
		}

		inline void SetPrimaryColorUint(unsigned int color) {
			primaryColorR = (unsigned char)((color >> 16) & 0xFF);
			primaryColorG = (unsigned char)((color >> 8) & 0xFF);
			primaryColorB = (unsigned char)(color & 0xFF);
		}

		inline void SetClearColorUint(unsigned int color) {
			clearColorR = (unsigned char)((color >> 16) & 0xFF);
			clearColorG = (unsigned char)((color >> 8) & 0xFF);
			clearColorB = (unsigned char)(color & 0xFF);
		}

		inline void SaveColors() {
			originalPrimaryColorR = primaryColorR;
			originalPrimaryColorG = primaryColorG;
			originalPrimaryColorB = primaryColorB;
			originalClearColorR = clearColorR;
			originalClearColorG = clearColorG;
			originalClearColorB = clearColorB;
		}

		inline void RestoreColors() {
			primaryColorR = originalPrimaryColorR;
			primaryColorG = originalPrimaryColorG;
			primaryColorB = originalPrimaryColorB;
			clearColorR = originalClearColorR;
			clearColorG = originalClearColorG;
			clearColorB = originalClearColorB;
		}
		void DisplayFps(int x, int y);

		//For Turtle graphics
		void MoveTo(int x, int y);
		void TurnTo(float angle);
		void TurnCW(float angleDelta);
		void TurnCCW(float angleDelta);
		void Forward(int distance, bool draw);
		void Backward(int distance, bool draw);
	private:
		float tgX;
		float tgY;
		float tgAngle;
		//~


	private:
		std::vector<spn::Vec2d<int>> floodFillStack;
		Rect clipRect;
		RFont * font;
		unsigned char * pixBuffer;
		unsigned int width;
		unsigned int height;
		unsigned int channels;
		unsigned int pitch;
		unsigned int numOfPixels;
		unsigned int pixelDataLength;
		float aspectRatio;
		float lastFrameTime;
		unsigned char primaryColorR;
		unsigned char primaryColorG;
		unsigned char primaryColorB;
		unsigned char clearColorR;
		unsigned char clearColorG;
		unsigned char clearColorB;
		float strokeRadius;
		float strokeRadiusSquared;
		bool isAlphaBlendingEnabled;

		unsigned char originalPrimaryColorR;
		unsigned char originalPrimaryColorG;
		unsigned char originalPrimaryColorB;

		unsigned char originalClearColorR;
		unsigned char originalClearColorG;
		unsigned char originalClearColorB;

		void BitBlockTransfer(
			unsigned char* srcPixels,
			int srcTotalWidth,
			int srcTotalHeight,
			int dstXStart,
			int dstYStart,
			int srcXStart = 0,
			int srcYStart = 0,
			int srcWidth = -1,
			int srcHeight = -1,
			int chromaR = -1,
			int chromaG = -1,
			int chromaB = -1,
			int newColorR = -1,
			int newColorG = -1,
			int newColorB = -1
		);
	};
}


#endif
