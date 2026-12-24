#ifndef SPN_AFFINE_TRANSFORM_H
#define SPN_AFFINE_TRANSFORM_H
#include "spn_geom.h"
#include <cmath>

namespace spn
{
	template <typename T>
	class AffineTransform
	{
	public:
		AffineTransform();
		AffineTransform(const AffineTransform<T>& rhs);
		//Methods to set transformations
		void SetIdentity();
		void SetTranslation(T tx, T ty);
		void SetRotation(T angleInRadians);
		void SetScale(T sfx, T sfy);
		void SetHorizontalShear(T shx);
		void SetVerticalShear(T shy);

		//For chaining
		//Post multiply transformations
		AffineTransform<T>& ThenTranslate(T tx, T ty);
		AffineTransform<T>& ThenRotate(T angleInRadians);
		AffineTransform<T>& ThenScale(T sfx, T sfy);
		AffineTransform<T>& ThenHorizontalShear(T shx);
		AffineTransform<T>& ThenVerticalShear(T shy);

		//Pre multiply transformations
		AffineTransform<T>& BeforeTranslate(T tx, T ty);
		AffineTransform<T>& BeforeRotate(T angleInRadians);
		AffineTransform<T>& BeforeScale(T sfx, T sfy);
		AffineTransform<T>& BeforeHorizontalShear(T shx);
		AffineTransform<T>& BeforeVerticalShear(T shy);

		void TransformVector(spn::Vec3d<T>& v) const;
		void PreMultiply(const AffineTransform<T>& t);
		void PostMultiply(const AffineTransform<T>& t);
		bool IsInvertible();
		bool Invert();
		AffineTransform<T>& operator*=(const AffineTransform<T>& rhsTransform);
		AffineTransform<T>& operator=(const AffineTransform<T>& rhs);
		AffineTransform<T>& Reset();
		

		
		const T* Data() const;
		T Determinant() const;
	private:
		
		T m[9]; //matrix layout: row major
	};
}

#endif
