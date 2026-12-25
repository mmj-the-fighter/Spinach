#ifndef SPN_RFONT_H
#define SPN_RFONT_H
#include <string>
#include "spn_image.h"

namespace spn
{
	class RFont
	{
	public:
		RFont(const char* fontImageFileName, const char* fontCsvFileName);
		~RFont();
		inline bool IsInitSucceded(){
			return isInitSuccess;
		}
		inline Canvas* GetCanvas(){
			return image->GetCanvas();
		}
		inline int GetCellWidth(){
			return cellWidth;
		}
		inline int GetCellHeight(){
			return cellHeight;
		}
		inline int GetCharWidth(unsigned char c){
			return fontWidth[c];
		}
		inline int GetCharHeight(){
			return fontHeight;
		}
		inline unsigned char GetBaseChar(){
			return baseChar;
		}
		RFont* Clone();
	private:
		RFont(RFont& c, spn::Image *image);
		spn::Image *image;
		unsigned char baseChar = 1;
		int cellWidth = 1;
		int cellHeight = 1;
		int fontHeight = 1;
		int fontWidth[256];
		bool isInitSuccess = false;
		bool Create(const char* fontImageFileName, const char* fontCsvFileName);
		void Destroy();
	};
}

#endif
