#include <iostream>
#include <cmath>
#include <cstring>
#include <cstdio>
#include <algorithm>
#include "spn_canvas.h"
#include "spn_image.h"
#include "spn_rfont.h"
#include "../common/spn_utils.h"

namespace spn 
{
	Canvas::Canvas(unsigned int aWidth, unsigned int aHeight)
		: tgX(0.0f),
		tgY(0.0f),
		tgAngle(0.0f),

		floodFillStack(),
		clipRect(),
		font(nullptr),
		pixBuffer(nullptr),

		width(aWidth),
		height(aHeight),
		channels(4),
		pitch(static_cast<size_t>(aWidth) * 4),
		numOfPixels(static_cast<size_t>(aWidth)* aHeight),
		pixelDataLength(numOfPixels* channels),

		aspectRatio(aHeight != 0
			? static_cast<float>(aWidth) / static_cast<float>(aHeight)
			: 0.0f),

		lastFrameTime(0.0f),

		primaryColorR(255),
		primaryColorG(255),
		primaryColorB(255),

		clearColorR(0),
		clearColorG(0),
		clearColorB(0),

		strokeRadius(1.0f),
		strokeRadiusSquared(1.0f),
		isAlphaBlendingEnabled(false),

		originalPrimaryColorR(255),
		originalPrimaryColorG(255),
		originalPrimaryColorB(255),

		originalClearColorR(0),
		originalClearColorG(0),
		originalClearColorB(0)
	{
		if (numOfPixels > std::numeric_limits<size_t>::max() / channels) {
			throw std::length_error("Canvas buffer size overflow");
		}

		if (pixelDataLength > 0) {
			pixBuffer = new unsigned char[pixelDataLength]();
		}

		clipRect.left = 0;
		clipRect.top = 0;
		clipRect.width = aWidth;
		clipRect.height = aHeight;
	}

	Canvas::~Canvas(){
		if (pixBuffer != nullptr) {
			delete[] pixBuffer;
			pixBuffer = nullptr;
		}
		if (font != nullptr){
			delete font;
			font = nullptr;
		}
	}

	Canvas* Canvas::Clone(){
		Canvas* newCanvas = new Canvas(width, height);
		if (pixBuffer != nullptr) {
			memcpy(newCanvas->GetPixelBuffer(), GetPixelBuffer(), pixelDataLength);
		}
		if (font != nullptr){
			RFont* newFont = font->Clone();
			newCanvas->SetFont(newFont);
		}
		return newCanvas;
	}


	void Canvas::DisplayFps(int x, int y) {
		float ft = GetLastFrameTime();
		if (ft < 0.00001) {
			return;
		}
		char fpsCString[128];
		std::sprintf(fpsCString, "%0.02f fps", 1.0 / ft);
		DrawCString(fpsCString, x, y);
	}

	void Canvas::ReserveFloodFillStack(size_t size) {
		if(size == 0){
			floodFillStack.reserve(numOfPixels);
		}
		else {
			floodFillStack.reserve(size);
		}
		
	}

	//For debugging 
	void Canvas::FillAnything()
	{
		unsigned int half = numOfPixels * 4 / 2;
		for (unsigned int i = 0; i < numOfPixels * 4; i += 4) {
			if (i < half){
				pixBuffer[i] = 128;
				pixBuffer[i + 1] = 0;
				pixBuffer[i + 2] = 0;
				pixBuffer[i + 3] = 255;
			}
			else{
				pixBuffer[i] = 0;
				pixBuffer[i + 1] = 255;
				pixBuffer[i + 2] = 0;
				pixBuffer[i + 3] = 255;
			}
		}
	}


	void Canvas::FloodFillNr(
		int x,
		int y,
		unsigned int targetColor,
		unsigned int replacementColor
	) {
		/*
		floodfill x y tcolor rcolor :
			push x y to stack
			while stack not empty :
				t = pop stack
				if t is out of screen bounds
					continue;
				if color at t is not tcolor
					continue
				replace color of t with rcolor
				push 4 neighbours of t to stack
			while end
		floodfill end
		*/
		unsigned char tr = (unsigned char)((targetColor >> 16) & 0xFF);
		unsigned char tg = (unsigned char)((targetColor >> 8) & 0xFF);
		unsigned char tb = (unsigned char)(targetColor & 0xFF);
		unsigned char rr = (unsigned char)((replacementColor >> 16) & 0xFF);
		unsigned char rg = (unsigned char)((replacementColor >> 8) & 0xFF);
		unsigned char rb = (unsigned char)(replacementColor & 0xFF);
		floodFillStack.clear();
		floodFillStack.push_back({ x,y });
		while (!floodFillStack.empty()) {
			spn::Vec2d<int> t = floodFillStack.back();
			floodFillStack.pop_back();
			if (IsOutsideBounds(t.x, t.y)) {
				continue;
			}
			unsigned char* loc = pixBuffer + pitch * t.y + t.x * channels;
			unsigned char b = *loc;
			unsigned char g = *(loc + 1);
			unsigned char r = *(loc + 2);
			if (r != tr || g != tg || b != tb) {
				continue;
			}
			*loc = rb;
			*(loc + 1) = rg;
			*(loc + 2) = rr;
			floodFillStack.push_back({ t.x+1,t.y });
			floodFillStack.push_back({ t.x-1,t.y });
			floodFillStack.push_back({ t.x,t.y-1 });
			floodFillStack.push_back({ t.x,t.y+1 });
		}
	}
	void Canvas::FloodFillR(
		int x,
		int y,
		unsigned int targetColor,
		unsigned int replacementColor
	) {
		if (IsOutsideBounds(x, y)) {
			return;
		}
		unsigned char tr = (unsigned char)((targetColor >> 16) & 0xFF);
		unsigned char tg = (unsigned char)((targetColor >> 8) & 0xFF);
		unsigned char tb = (unsigned char)(targetColor & 0xFF);
		unsigned char* loc = pixBuffer + pitch * y + x * channels;
		unsigned char b = *loc;
		unsigned char g = *(loc + 1);
		unsigned char r = *(loc + 2);
		if (r != tr || g != tg || b != tb) {
			return;
		}
		unsigned char rr = (unsigned char)((replacementColor >> 16) & 0xFF);
		unsigned char rg = (unsigned char)((replacementColor >> 8) & 0xFF);
		unsigned char rb = (unsigned char)(replacementColor & 0xFF);
		*loc = rb;
		*(loc+1) = rg;
		*(loc+2) = rr;
		FloodFillR(x + 1, y, targetColor, replacementColor);
		FloodFillR(x - 1, y, targetColor, replacementColor);
		FloodFillR(x, y-1, targetColor, replacementColor);
		FloodFillR(x, y+1, targetColor, replacementColor);
	}

	void Canvas::FlipHorizontally() 
	{
		for (unsigned int y = 0; y < height; ++y)
		{
			for (unsigned int x = 0; x < width/2; ++x)
			{
				unsigned char* aLoc = pixBuffer + pitch * y + x * channels;
				unsigned char* bLoc = pixBuffer + pitch * y + (width-1-x) * channels;

				unsigned char tBlue = *aLoc;
				unsigned char tGreen = *(aLoc+1);
				unsigned char tRed = *(aLoc+2);
				unsigned char tAlpha = *(aLoc+3);

				*aLoc = *bLoc;
				*(aLoc+1) = *(bLoc+1);
				*(aLoc+2) = *(bLoc+2);
				*(aLoc+3) = *(bLoc+3);

				*bLoc = tBlue;
				*(bLoc + 1) = tGreen;
				*(bLoc + 2) = tRed;
				*(bLoc + 3) = tAlpha;
			}
		}
	}

	void Canvas::FlipVertically() 
	{
		
		for (unsigned int x = 0; x < width; ++x)
		{
			for (unsigned int y = 0; y < height/2; ++y)
			{
				unsigned char* aLoc = pixBuffer + pitch * y + x * channels;
				unsigned char* bLoc = pixBuffer + pitch * (height-1-y) + x * channels;

				unsigned char tBlue = *aLoc;
				unsigned char tGreen = *(aLoc + 1);
				unsigned char tRed = *(aLoc + 2);
				unsigned char tAlpha = *(aLoc + 3);

				*aLoc = *bLoc;
				*(aLoc + 1) = *(bLoc + 1);
				*(aLoc + 2) = *(bLoc + 2);
				*(aLoc + 3) = *(bLoc + 3);

				*bLoc = tBlue;
				*(bLoc + 1) = tGreen;
				*(bLoc + 2) = tRed;
				*(bLoc + 3) = tAlpha;
			}
		}
	}

	void Canvas::Clear()
	{
		for (unsigned int i = 0; i < numOfPixels*4; i += 4) {
			pixBuffer[i] = clearColorB;
			pixBuffer[i + 1] = clearColorG;
			pixBuffer[i + 2] = clearColorR;
			pixBuffer[i + 3] = 255;
		}
	}

	void Canvas::ClearWithColor(unsigned char red, unsigned char green, unsigned char blue)
	{
		for (unsigned int i = 0; i < numOfPixels * 4; i += 4) {
			pixBuffer[i] = blue;
			pixBuffer[i + 1] = green;
			pixBuffer[i + 2] = red;
			pixBuffer[i + 3] = 255;
		}
	}

	//AI generated code
	void Canvas::DrawVLine(int x, int y0, int y1)
	{
		if (x < 0 || static_cast<unsigned int>(x) >= width) {
			return;
		}
			
		if (y0 > y1) {
			std::swap(y0, y1);
		}
			
		if (y0 < 0) {
			y0 = 0;
		}
			
		if (static_cast<unsigned int>(y1) >= height) {
			y1 = static_cast<int>(height) - 1;
		}
		
		unsigned char* loc = pixBuffer + y0 * pitch + x * 4;
		int count = y1 - y0 + 1;
		while (count--)
		{
			*loc = primaryColorB;
			*(loc + 1) = primaryColorG;
			*(loc + 2) = primaryColorR;
			loc += pitch;
		}
	}

	//AI generated code
	void Canvas::DrawHLine(int y, int x0, int x1)
	{
		if (y < 0 || static_cast<unsigned int>(y) >= height) {
			return;
		}

		if (x0 > x1) {
			std::swap(x0, x1);
		}

		if (x0 < 0) {
			x0 = 0;
		}

		if (static_cast<unsigned int>(x1) >= width) {
			x1 = static_cast<int>(width) - 1;
		}

		unsigned char* loc = pixBuffer + y * pitch + x0 * 4;
		int count = x1 - x0 + 1;
		while (count--)
		{
			*loc = primaryColorB;
			*(loc + 1) = primaryColorG;
			*(loc + 2) = primaryColorR;
			loc += 4;
		}
	}


	void Canvas::DrawDashedVLine(int x, int y0, int y1)
	{
		float dashon = 0.7f;
		float segmentDistance = 15.0f;
		float dashonDist = dashon * segmentDistance;
		float distanceCovered = 0;

		if (x < 0 || static_cast<unsigned int>(x) >= width) {
			return;
		}

		if (y0 > y1) {
			std::swap(y0, y1);
		}

		if (y0 < 0) {
			y0 = 0;
		}

		if (static_cast<unsigned int>(y1) >= height) {
			y1 = static_cast<int>(height) - 1; 
		}

		unsigned char* loc = pixBuffer + y0 * pitch + x * 4;
		int count = y1 - y0 + 1;
		while (count--)
		{
			bool isVisible = std::fmod(distanceCovered, segmentDistance) < dashonDist;
			if (isVisible) {
				*loc = primaryColorB;
				*(loc + 1) = primaryColorG;
				*(loc + 2) = primaryColorR;
			}
			loc += pitch;
			distanceCovered += 1;
		}
	}

	
	void Canvas::DrawDashedHLine(int y, int x0, int x1)
	{
		float dashon = 0.7f;
		float segmentDistance = 15.0f;
		float dashonDist = dashon * segmentDistance;
		float distanceCovered = 0.0f;

		if (y < 0 || static_cast<unsigned int>(y) >= height) {
			return;
		}

		if (x0 > x1) {
			std::swap(x0, x1);
		}

		if (x0 < 0) {
			x0 = 0;
		}

		if (static_cast<unsigned int>(x1) >= width) {
			x1 = static_cast<int>(width) - 1;
		}

		unsigned char* loc = pixBuffer + y * pitch + x0 * 4;
		int count = x1 - x0 + 1;
		while (count--)
		{
			bool isVisible = std::fmod(distanceCovered, segmentDistance) < dashonDist;
			if (isVisible) {
				*loc = primaryColorB;
				*(loc + 1) = primaryColorG;
				*(loc + 2) = primaryColorR;
			}
			loc += 4;
			distanceCovered += 1;
		}
	}


	void Canvas::DrawDashedLine(int x0, int y0, int x1, int y1)
	{
		float dashon = 0.7f;
		float segmentDistance = 15.0f;
		float dashonDist = dashon * segmentDistance;
		float distanceCovered = 0.0f;

		if (IsOutsideBounds(x0, y0) || IsOutsideBounds(x1, y1)) {
			return;
		}

		float x, y, xIncr, yIncr;
		int steps;
		int dx = x1 - x0;
		int dy = y1 - y0;


		if (abs(dx) > abs(dy)) {
			steps = abs(dx);
		}
		else {
			steps = abs(dy);
		}
		xIncr = dx / static_cast<float>(steps);
		yIncr = dy / static_cast<float>(steps);

		
		x = static_cast<float>(x0);
		y = static_cast<float>(y0);
		for (int i = 0; i < steps; i++) {
			int ix = static_cast<int>(x + 0.5f);
			int iy = static_cast<int>(y + 0.5f);
			unsigned char* dstLoc = pixBuffer + pitch * iy + ix * channels;
			bool isVisible = std::fmod(distanceCovered, segmentDistance) < dashonDist;
			if (isVisible) {
				*dstLoc++ = primaryColorB;
				*dstLoc++ = primaryColorG;
				*dstLoc++ = primaryColorR;
				*dstLoc = 255;
			}
			else {
				dstLoc += 4;
			}

			x += xIncr;
			y += yIncr;
			distanceCovered += sqrt(xIncr * xIncr + yIncr * yIncr);
		}
	}

	void Canvas::DrawLine(int x0, int y0, int x1, int y1)
	{
		if (IsOutsideBounds(x0, y0) || IsOutsideBounds(x1, y1)) {
			return;
		}
		
		
		

		float x, y, xIncr, yIncr;
		int steps;
		int dx = x1 - x0;
		int dy = y1 - y0;

		if (abs(dx) > abs(dy)) {
			steps = abs(dx);
		}
		else {
			steps = abs(dy);
		}
		xIncr = dx / static_cast<float>(steps);
		yIncr = dy / static_cast<float>(steps);
		x = static_cast<float>(x0);
		y = static_cast<float>(y0);
		for (int i = 0; i < steps; i++) {
			int ix = static_cast<int>(x + 0.5f);
			int iy = static_cast<int>(y + 0.5f);
			unsigned char* dstLoc = pixBuffer + pitch * iy + ix * channels;
			*dstLoc++ = primaryColorB;
			*dstLoc++ = primaryColorG;
			*dstLoc++ = primaryColorR;
			*dstLoc = 255;
			x += xIncr;
			y += yIncr;
		}
	}

	void Canvas::DrawDot(int x, int y) {
		int minx = static_cast<int>(x - strokeRadius);
		int miny = static_cast<int>(y - strokeRadius);
		int maxx = static_cast<int>(x + strokeRadius);
		int maxy = static_cast<int>(y + strokeRadius);

		for (int yy = miny; yy <= maxy; ++yy)
		{
			for (int xx = minx; xx <= maxx; ++xx)
			{
				if (IsOutsideBounds(xx, yy)) {
					continue;
				}
				int dx = xx - x;
				int dy = yy - y;

				if (dx * dx + dy * dy <= strokeRadiusSquared)
				{
					unsigned char* dstLoc = pixBuffer + pitch * yy + xx * channels;
					*dstLoc++ = primaryColorB;
					*dstLoc++ = primaryColorG;
					*dstLoc++ = primaryColorR;
					*dstLoc = 255;
				}
			}
		}
	}

	void Canvas::DrawStroke(int x0, int y0, int x1, int y1)
	{
		if (x0 < clipRect.left) {
			x0 = clipRect.left;
		}
		else if (x0 >= clipRect.left + clipRect.width) {
			x0 = clipRect.left + clipRect.width - 1;
		}

		if (y0 < clipRect.top) {
			y0 = clipRect.top;
		}
		else if (y0 >= clipRect.top + clipRect.height) {
			y0 = clipRect.top + clipRect.height - 1;
		}

		if (x1 < clipRect.left) {
			x1 = clipRect.left;
		}
		else if (x1 >= clipRect.left + clipRect.width) {
			x1 = clipRect.left + clipRect.width - 1;
		}

		if (y1 < clipRect.top) {
			y1 = clipRect.top;
		}
		else if (y1 >= clipRect.top + clipRect.height) {
			y1 = clipRect.top + clipRect.height - 1;
		}



		//if (x0 < 0 || x0 > width - 1 || y0 < 0 || y0 > height - 1) {
		//	return;
		//}
		//if (x1 < 0 || x1 > width - 1 || y1 < 0 || y1 > height - 1) {
		//	return;
		//}

		float x, y, xIncr, yIncr;
		int steps;
		int dx = x1 - x0;
		int dy = y1 - y0;

		if (abs(dx) > abs(dy)) {
			steps = abs(dx);
		}
		else {
			steps = abs(dy);
		}
		xIncr = dx / static_cast<float>(steps);
		yIncr = dy / static_cast<float>(steps);
		x = static_cast<float>(x0);
		y = static_cast<float>(y0);
		for (int i = 0; i < steps; i++) {
			int ix = static_cast<int>(x + 0.5f);
			int iy = static_cast<int>(y + 0.5f);

			//DrawFilledCircle(ix, iy, radius);

			int minx = static_cast<int>(ix - strokeRadius);
			int miny = static_cast<int>(iy - strokeRadius);
			int maxx = static_cast<int>(ix + strokeRadius);
			int maxy = static_cast<int>(iy + strokeRadius);

			for (int yy = miny; yy <= maxy; ++yy)
			{
				for (int xx = minx; xx <= maxx; ++xx)
				{
					if (IsOutsideBounds(xx, yy)) {
						continue;
					}
					int dx = xx - ix;
					int dy = yy - iy;

					if (dx * dx + dy * dy <= strokeRadiusSquared)
					{
						unsigned char* dstLoc = pixBuffer + pitch * yy + xx * channels;
						*dstLoc++ = primaryColorB;
						*dstLoc++ = primaryColorG;
						*dstLoc++ = primaryColorR;
						*dstLoc = 255;
					}
				}
			}
			x += xIncr;
			y += yIncr;
		}
	}
	void Canvas::DrawDashedRectangle(int left, int top, int right, int bottom) {
		if (IsOutsideBounds(left, top) ||
			IsOutsideBounds(right, bottom)) {
			return;
		}
		DrawDashedHLine(top, left, right);
		DrawDashedHLine(bottom, left, right);
		DrawDashedVLine(left, top, bottom);
		DrawDashedVLine(right, top, bottom);
	}
	void Canvas::DrawRectangle(int left, int top, int right, int bottom) {
		if (IsOutsideBounds(left, top) || IsOutsideBounds(right, bottom)) {
			return;
		}
		//DrawLine(left, top, right, top);
		//DrawLine(right, top, right, bottom);
		//DrawLine(right, bottom, left, bottom);
		//DrawLine(left, bottom, left, top);
		DrawHLine(top, left, right);
		DrawHLine(bottom, left, right);
		DrawVLine(left, top, bottom);
		DrawVLine(right, top, bottom);
	}


	void Canvas::DrawFilledRectangle(int left, int top, int right, int bottom) {

		unsigned char* loc;
		int x, y;

		if (width == 0 || height == 0) {
			return;
		}

		//clip points
		// Left
		if (left < 0) {
			left = 0;
		}
		else if (static_cast<unsigned int>(left) >= width) {
			left = static_cast<int>(width) - 1;
		}

		// Right
		if (right < 0) {
			right = 0;
		}
		else if (static_cast<unsigned int>(right) >= width) {
			right = static_cast<int>(width) - 1;
		}

		// Top
		if (top < 0) {
			top = 0;
		}
		else if (static_cast<unsigned int>(top) >= height) {
			top = static_cast<int>(height) - 1;
		}

		// Bottom
		if (bottom < 0) {
			bottom = 0;
		}
		else if (static_cast<unsigned int>(bottom) >= height) {
			bottom = static_cast<int>(height) - 1;
		}

		for (y = top; y <= bottom; ++y)
		{
			for (x = left; x <= right; ++x)
			{
				loc = pixBuffer + pitch * y + x * channels;
				*loc++ = primaryColorB;
				*loc++ = primaryColorG;
				*loc++ = primaryColorR;
				*loc = 255;
			}
		}
	}

	void Canvas::DrawImage(Image* image, int x, int y)
	{
		Canvas *imCanvas = image->GetCanvas();
		BitBlockTransfer(imCanvas->GetPixelBuffer(),
			imCanvas->GetWidth(),
			imCanvas->GetHeight(),
			x, y);
	}

	void Canvas::DrawSubImage(Image* image, int x, int y,
		int tileStartX, int tileStartY,
		int tileWidth, int tileHeight
	) {
		Canvas* imCanvas = image->GetCanvas();

		BitBlockTransfer(imCanvas->GetPixelBuffer(),
			imCanvas->GetWidth(),
			imCanvas->GetHeight(),
			x, y, tileStartX, tileStartY, tileWidth, tileHeight);


	}
	
	void Canvas::DrawSubImage(Image* image, int x, int y, spn::Rect& sr) {
		Canvas* imCanvas = image->GetCanvas();
		BitBlockTransfer(imCanvas->GetPixelBuffer(),
			imCanvas->GetWidth(),
			imCanvas->GetHeight(),
			x, y, 
			sr.left, sr.top, sr.width, sr.height
		);
	}

	void Canvas::DrawImageChromaKeyed(Image* image,
		int x, int y,
		int chromaR, int chromaG, int chromaB)
	{
		Canvas *imCanvas = image->GetCanvas();
		BitBlockTransfer(imCanvas->GetPixelBuffer(),
			imCanvas->GetWidth(),
			imCanvas->GetHeight(), x, y, 0, 0, -1, -1, 
			chromaR, chromaG, chromaB);
	}

	void Canvas::DrawSubImageChromaKeyed(Image* image,
		int x, int y,
		int tileStartX, int tileStartY,
		int tileWidth, int tileHeight,
		int chromaR, int chromaG, int chromaB
	) {
		Canvas* imCanvas = image->GetCanvas();

		BitBlockTransfer(imCanvas->GetPixelBuffer(),
			imCanvas->GetWidth(),
			imCanvas->GetHeight(),
			x, y, tileStartX, tileStartY, tileWidth, tileHeight,
			chromaR, chromaG, chromaB);

	}

	void Canvas::DrawChar(char ch, int x, int y) {
		if (ch == ' ' || font == nullptr) {
			return;
		}
		int atlasWidth = font->GetCanvas()->GetWidth();
		int atlasHeight = font->GetCanvas()->GetHeight();
		int cellWidth = font->GetCellWidth();
		int cellHeight = font->GetCellHeight();
		int maxCols = atlasWidth / cellWidth;
		unsigned char baseChar = font->GetBaseChar();
		unsigned char* srcPixels = font->GetCanvas()->GetPixelBuffer();
		if (srcPixels == nullptr) {
			return;
		}
		int xpos = x;
		int i = 0;
		unsigned char c = ch;
		unsigned char charDiff = c - baseChar;
		int row = charDiff / maxCols;
		int col = charDiff - (row * maxCols);
		int atlasX = col * cellWidth;
		int atlasY = row * cellHeight;
		//draw a region of atlas at xpos
		BitBlockTransfer(srcPixels, atlasWidth, atlasHeight,
				xpos, y, atlasX, atlasY, cellWidth,
				cellHeight, 0, 0, 0, primaryColorR,
				primaryColorG, primaryColorB);

	}

	void Canvas::DrawCString(const char* text, int x, int y)
	{
		if (font == nullptr) {
			return;
		}
		int atlasWidth = font->GetCanvas()->GetWidth();
		int atlasHeight = font->GetCanvas()->GetHeight();
		int cellWidth = font->GetCellWidth();
		int cellHeight = font->GetCellHeight();
		int maxCols = atlasWidth / cellWidth;
		unsigned char baseChar = font->GetBaseChar();
		unsigned char* srcPixels = font->GetCanvas()->GetPixelBuffer();
		if (srcPixels == nullptr){
			return;
		}
		
		
		int xpos = x;
		int i = 0;
		unsigned char c;
		while ((c = text[i]) != '\0') {
			if (c != ' ') {
				unsigned char charDiff = c - baseChar;
				int row = charDiff / maxCols;
				int col = charDiff - (row*maxCols);
				int atlasX = col * cellWidth;
				int atlasY = row * cellHeight;
				//draw a region of atlas at xpos
				BitBlockTransfer(srcPixels, atlasWidth, atlasHeight,
					xpos, y, atlasX, atlasY, cellWidth,
					cellHeight, 0, 0, 0, primaryColorR,
					primaryColorG, primaryColorB);
			}
			xpos += font->GetCharWidth(c);
			++i;
		}


	}

	void Canvas::DrawCStringInRange(const char* text, int startIndex, int endIndex, int x, int y) {
		if (font == nullptr) {
			return;
		}
		int atlasWidth = font->GetCanvas()->GetWidth();
		int atlasHeight = font->GetCanvas()->GetHeight();
		int cellWidth = font->GetCellWidth();
		int cellHeight = font->GetCellHeight();
		int maxCols = atlasWidth / cellWidth;
		unsigned char baseChar = font->GetBaseChar();
		unsigned char* srcPixels = font->GetCanvas()->GetPixelBuffer();
		if (srcPixels == nullptr) {
			return;
		}


		int xpos = x;
		int i = 0;
		unsigned char c;
		for (i = startIndex; i <= endIndex; i++) {
			c = text[i];
			if (c != ' ') {
				unsigned char charDiff = c - baseChar;
				int row = charDiff / maxCols;
				int col = charDiff - (row * maxCols);
				int atlasX = col * cellWidth;
				int atlasY = row * cellHeight;
				//draw a region of atlas at xpos
				BitBlockTransfer(srcPixels, atlasWidth, atlasHeight,
					xpos, y, atlasX, atlasY, cellWidth,
					cellHeight, 0, 0, 0, primaryColorR,
					primaryColorG, primaryColorB);
			}
			xpos += font->GetCharWidth(c);
		}


	}

	void Canvas::GetCharDisplaySize(char c, float& w, float& h) {
		if (font == nullptr) {
			w = 0;
			h = 0;
		}
		//int textHeight = font->GetCellHeight();
		int textHeight = font->GetCharHeight();
		int textWidth = font->GetCharWidth(c);
		w = static_cast<float>(textWidth);
		h = static_cast<float>(textHeight);
	}


	void Canvas::GetCStringDisplaySize(const char* text, float& w, float& h) {
		if (font == nullptr) {
			w = 0;
			h = 0;
		}
		int textHeight = font->GetCharHeight();
		unsigned char c;
		int textWidth = 0;
		for (int i = 0; (c = text[i]) != '\0'; i++) {
			textWidth += font->GetCharWidth(c);
		}
		w = static_cast<float>(textWidth);
		h = static_cast<float>(textHeight);
	}

	void Canvas::GetCStringDisplaySizeInRange(const char* text, int start, int end, float& w, float& h)
	{
		if (font == nullptr) {
			w = 0;
			h = 0;
		}
		int textHeight = font->GetCharHeight();
		unsigned char c;
		int textWidth = 0;
		for (int i = start; i <= end && (c = text[i]) != '\0'; i++) {
			textWidth += font->GetCharWidth(c);
		}
		w = static_cast<float>(textWidth);
		h = static_cast<float>(textHeight);
	}

	void Canvas::SetAlpha(float alpha) {
		unsigned char ialpha = static_cast<unsigned char>( 
			std::clamp(alpha * 255.0f, 0.0f, 255.0f) 
			);
		for (unsigned int y = 0; y < height; ++y) {
			for (unsigned int x = 0; x < width; ++x) {
				unsigned char* loc = pixBuffer + pitch * y + x * 4;
				*(loc + 3) = ialpha;
			}
		}
	}

	void Canvas::SetClippingRectangle(int aLeft, int aTop, int aWidth, int aHeight) {
		clipRect.left = aLeft;
		clipRect.top = aTop;
		clipRect.width = aWidth;
		clipRect.height = aHeight;
	}

	void Canvas::BitBlockTransfer(
		unsigned char* srcPixels,
		int srcTotalWidth,
		int srcTotalHeight,
		int dstXStart,
		int dstYStart,
		int srcXStart,
		int srcYStart,
		int srcWidth,
		int srcHeight,
		int chromaR,
		int chromaG,
		int chromaB,
		int newColorR,
		int newColorG,
		int newColorB
	) {
#define ONEOVER255 0.00392156862745098f
		bool isSourceCropped = srcWidth > 0 && srcHeight > 0;
		if (!isSourceCropped) {
			srcWidth = srcTotalWidth;
			srcHeight = srcTotalHeight;
		}
		int dstX, dstY;
		int numOfChannels = channels;
		unsigned char* dstPixels = pixBuffer;
		unsigned char* dstLoc, * srcLoc;
		int srcPitch = srcTotalWidth * numOfChannels;
		//int dstWidth = width;
		//int dstHeight = height;
		int dstPitch = pitch;
		int x, y;


		// culling
		if (
			//(dstXStart + srcWidth < 0 || dstXStart >= width) ||
			//(dstYStart + srcHeight < 0 || dstYStart >= height)
			//)

			(dstXStart + srcWidth < 0 || dstXStart >= clipRect.left + clipRect.width) ||
			(dstYStart + srcHeight < 0 || dstYStart >= clipRect.top + clipRect.height)
			)
		{
			return;
		}


		//compute intersection of e.g.: r1(image) with r2(screen) 
		Rect r1;
		r1.left = dstXStart;
		r1.top = dstYStart;
		r1.width = srcWidth;
		r1.height = srcHeight;

		Rect r2 = clipRect;
		//r2.left = 0;
		//r2.top = 0;
		//r2.width = dstWidth;
		//r2.height = dstHeight;

		Rect ir;
		FindRectToRectIntersection(r1, r2, ir);


		// clip new
		int sx, sy, tw, th;
		int srcX, srcY;
		sx = ir.left - r1.left;
		sy = ir.top - r1.top;

		//correction
		tw = ir.width;
		th = ir.height;

		bool fColorReplace = newColorR >= 0 && newColorG >= 0 && newColorB >= 0;
		bool fChromaKeyed = chromaR >= 0 && chromaG >= 0 && chromaB >= 0;

		// iterate through source rectangle 
		// copy to destination
		for (srcY = srcYStart + sy, y = 0; srcY < (srcYStart + sy + th); ++srcY, ++y)
		{
			for (srcX = srcXStart + sx, x = 0; srcX < (srcXStart + sx + tw); ++srcX, ++x)
			{
				dstX = ir.left + x;
				dstY = ir.top + y;
				srcLoc = srcPixels + srcPitch * srcY + srcX * numOfChannels;
				dstLoc = dstPixels + dstPitch * dstY + dstX * numOfChannels;
				unsigned char sB = *srcLoc;
				unsigned char sG = *(srcLoc + 1);
				unsigned char sR = *(srcLoc + 2);
				unsigned char sA = *(srcLoc + 3);
				bool dontDraw = fChromaKeyed && chromaB == sB && chromaG == sG && chromaR == sR;
				if (dontDraw) {
					continue;
				}
				if (fColorReplace) {
					sB = newColorB;
					sG = newColorG;
					sR = newColorR;
				}
				if (!isAlphaBlendingEnabled) {
					*dstLoc++ = sB;
					*dstLoc++ = sG;
					*dstLoc++ = sR;
					*dstLoc = sA;
					srcLoc += 4;
				}
				else {
					float srcAlpha = sA * ONEOVER255;
					float oneMinusSrcAlpha = 1.0f - srcAlpha;
					float b = srcAlpha * sB + oneMinusSrcAlpha * (*dstLoc);
					float g = srcAlpha * sG + oneMinusSrcAlpha * (*(dstLoc + 1));
					float r = srcAlpha * sR + oneMinusSrcAlpha * (*(dstLoc + 2));
					*dstLoc++ = static_cast<unsigned char> (b);
					*dstLoc++ = static_cast<unsigned char> (g);
					*dstLoc++ = static_cast<unsigned char> (r);
					*dstLoc = 255;
				}
			}
		}
#undef ONEOVER255
	}

	//For Turtle graphics
	void Canvas::MoveTo(int x, int y) {
		tgX = static_cast<float>(x);
		tgY = static_cast<float>(y);
	}

	void Canvas::TurnTo(float angle) {
		tgAngle = angle;
	}

	void Canvas::TurnCW(float angleDelta) {
		tgAngle += angleDelta;
	}

	void Canvas::TurnCCW(float angleDelta) {
		tgAngle += -angleDelta;
	}


	void Canvas::Forward(int distance, bool draw) {
		float prvX = tgX;
		float prvY = tgY;
		tgX += distance * cos(tgAngle);
		tgY += distance * sin(tgAngle);
		if (draw) {
			DrawLine(static_cast<int>(prvX),
				static_cast<int>(prvY),
				static_cast<int>(tgX), 
				static_cast<int>(tgY));
		}
	}


	void Canvas::Backward(int distance, bool draw) {
		float prvX = tgX;
		float prvY = tgY;
		tgX -= distance * cos(tgAngle);
		tgY -= distance * sin(tgAngle);
		if (draw) {
			DrawLine(static_cast<int>(prvX),
				static_cast<int>(prvY),
				static_cast<int>(tgX),
				static_cast<int>(tgY));
		}
	}


}
