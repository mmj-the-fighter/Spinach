#ifndef SPN_IMAGE_AFFINE_TRANSFORMER
#define SPN_IMAGE_AFFINE_TRANSFORMER

#include "spn_image.h"
#include "spn_affine_transform.h"
#include "spn_geom.h"

namespace spn {
	class ImageAffineTransformer
	{
	public:
		static bool IsTransformInvertible(AffineTransform<float>& at);
		
		static Image* MakeDestinationImage(
			Image* srcImage,
			Vec2d<float>& origin, 
			const AffineTransform<float>& at);
		
		static bool Transform(Image* srcImage, 
			Image* destImage, 
			Vec2d<float>& origin,
			AffineTransform<float>& at,
			SamplingMethod samplingMethdod);
		
		static Image* ApplyTransform(
			Image* img,
			AffineTransform<float>& at,
			Vec2d<float>& origin,
			SamplingMethod samplingMethod
		);

		static Image* ApplySRT(
			Image* img,
			float tx, float ty,
			float angle, float scaleFactor,
			Vec2d<float>& origin,
			SamplingMethod samplingMethod
		);

		static Image* ApplyScale(
			Image* img,
			float scaleFactor,
			Vec2d<float>& origin,
			SamplingMethod samplingMethod
		);

		static Image* ApplyRotation(
			Image* img,
			float angle,
			Vec2d<float>& origin,
			SamplingMethod samplingMethod
		);

		static Image* ApplyPivotRotation(
			Image* img,
			float angle,
			Vec2d<float>& pivot,
			Vec2d<float>& origin,
			SamplingMethod samplingMethod
		);

		static Image* ApplyTranslation(
			Image* img,
			float tx, float ty,
			Vec2d<float>& origin,
			SamplingMethod samplingMethod
		);

		static Image* ApplyHorizontalShear(
			Image* img,
			float shx,
			Vec2d<float>& origin,
			SamplingMethod samplingMethod);

		static Image* ApplyVerticalShear(
			Image* img,
			float shy,
			Vec2d<float>& origin,
			SamplingMethod samplingMethod);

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

#endif