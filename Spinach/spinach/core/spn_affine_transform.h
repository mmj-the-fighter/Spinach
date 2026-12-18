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
		void Identity();
		void Translate(T tx, T ty);
		void Rotate(T angleInRadians);
		void Scale(T sfx, T sfy);
		void HorizontalShear(T shx);
		void VerticalShear(T shy);
		void TransformVector(spn::Vec3d<T>& v) const;
		void PreMultiply(const AffineTransform<T>& t);
		void PostMultiply(const AffineTransform<T>& t);
		bool IsInvertible();
		bool Invert();
		AffineTransform<T>& operator*=(const AffineTransform<T>& rhsTransform);
		AffineTransform<T>& operator=(const AffineTransform<T>& rhs);
		
		const T* Data() const;
		T Determinant() const;
	private:
		
		T m[9]; //matrix layout: row major
	};
}

#endif
