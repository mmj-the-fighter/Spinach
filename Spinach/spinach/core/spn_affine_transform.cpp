#include <spn_affine_transform.h>

#include <cmath>

//AI generated implementation:
//TODO: optimize

namespace spn
{
	template <typename T>
	AffineTransform<T>::AffineTransform()
	{
		Identity();
	}

	template <typename T>
	void AffineTransform<T>::Identity() {
		m[0] = T(1); 	m[1] = T(0); 	m[2] = T(0);
		m[3] = T(0); 	m[4] = T(1);	m[5] = T(0);
		m[6] = T(0); 	m[7] = T(0); 	m[8] = T(1);
	}
	
	template <typename T>
	void AffineTransform<T>::Translate(T tx, T ty) {
		m[0] = T(1); 	m[1] = T(0); 	m[2] = tx;
		m[3] = T(0); 	m[4] = T(1);	m[5] = ty;
		m[6] = T(0); 	m[7] = T(0); 	m[8] = T(1);
	}
	
	template <typename T>
	void AffineTransform<T>::Rotate(T angleInRadians) {
		T c = cos(angleInRadians);
		T s = sin(angleInRadians);
		
		m[0] = c; 	m[1] = -s; 	m[2] = T(0);
		m[3] = s; 	m[4] = c;	m[5] =T(0);
		m[6] = T(0); 	m[7] = T(0); 	m[8] = T(1);
	}
	
	template <typename T>
	void AffineTransform<T>::Scale(T sfx, T sfy) {
		m[0] = sfx; 	m[1] = T(0); 	m[2] = T(0);
		m[3] = T(0); 	m[4] = sfy;	m[5] = T(0);
		m[6] = T(0); 	m[7] = T(0); 	m[8] = T(1);
	}

	template <typename T>
	void AffineTransform<T>::HorizontalShear(T shx) {
		m[0] = T(1);  m[1] = shx;   m[2] = T(0);
		m[3] = T(0);  m[4] = T(1);  m[5] = T(0);
		m[6] = T(0);  m[7] = T(0);  m[8] = T(1);
	}

	template <typename T>
	void AffineTransform<T>::VerticalShear(T shy) {
		m[0] = T(1);  m[1] = T(0);  m[2] = T(0);
		m[3] = shy;   m[4] = T(1);  m[5] = T(0);
		m[6] = T(0);  m[7] = T(0);  m[8] = T(1);
	}

	template <typename T>
	void AffineTransform<T>::TransformVector(spn::Vec3d<T>& v) const
	{
		T x = v.x;
		T y = v.y;
		T z = v.z;
		v.x = m[0] * x + m[1] * y + m[2] * z;
		v.y = m[3] * x + m[4] * y + m[5] * z;
		v.z = m[6] * x + m[7] * y + m[8] * z;
	}

	template <typename T>
	void AffineTransform<T>::PreMultiply(const AffineTransform<T>& t)
	{
		T r[9];
		r[0] = t.m[0]*m[0] + t.m[1]*m[3] + t.m[2]*m[6];
		r[1] = t.m[0]*m[1] + t.m[1]*m[4] + t.m[2]*m[7];
		r[2] = t.m[0]*m[2] + t.m[1]*m[5] + t.m[2]*m[8];

		r[3] = t.m[3]*m[0] + t.m[4]*m[3] + t.m[5]*m[6];
		r[4] = t.m[3]*m[1] + t.m[4]*m[4] + t.m[5]*m[7];
		r[5] = t.m[3]*m[2] + t.m[4]*m[5] + t.m[5]*m[8];

		r[6] = t.m[6]*m[0] + t.m[7]*m[3] + t.m[8]*m[6];
		r[7] = t.m[6]*m[1] + t.m[7]*m[4] + t.m[8]*m[7];
		r[8] = t.m[6]*m[2] + t.m[7]*m[5] + t.m[8]*m[8];
		for (int i = 0; i < 9; ++i)
			m[i] = r[i];
	}
	
	
	template <typename T>
	void AffineTransform<T>::PostMultiply(const AffineTransform<T>& t)
	{
		T r[9];
		r[0] = m[0]*t.m[0] + m[1]*t.m[3] + m[2]*t.m[6];
		r[1] = m[0]*t.m[1] + m[1]*t.m[4] + m[2]*t.m[7];
		r[2] = m[0]*t.m[2] + m[1]*t.m[5] + m[2]*t.m[8];

		r[3] = m[3]*t.m[0] + m[4]*t.m[3] + m[5]*t.m[6];
		r[4] = m[3]*t.m[1] + m[4]*t.m[4] + m[5]*t.m[7];
		r[5] = m[3]*t.m[2] + m[4]*t.m[5] + m[5]*t.m[8];

		r[6] = m[6]*t.m[0] + m[7]*t.m[3] + m[8]*t.m[6];
		r[7] = m[6]*t.m[1] + m[7]*t.m[4] + m[8]*t.m[7];
		r[8] = m[6]*t.m[2] + m[7]*t.m[5] + m[8]*t.m[8];
		for (int i = 0; i < 9; ++i) {
			m[i] = r[i];
		}
	}
	
	template <typename T>
	T AffineTransform<T>::Determinant() const
	{
		return
			m[0] * (m[4] * m[8] - m[5] * m[7])
			- m[1] * (m[3] * m[8] - m[5] * m[6])
			+ m[2] * (m[3] * m[7] - m[4] * m[6]);
	}

	template <typename T>
	bool AffineTransform<T>::IsInvertible() {
		T det = Determinant();
		return (det == 0) ? false : true;
	}
	
	template <typename T>
	bool AffineTransform<T>::Invert() {
		T det = Determinant();
		if (det == 0) {
			return false;
		}
		T invDet = 1.0 / det;
		T r[9];
		r[0] =  (m[4] * m[8] - m[5] * m[7]) * invDet;
		r[1] =  (m[2] * m[7] - m[1] * m[8]) * invDet;
		r[2] =  (m[1] * m[5] - m[2] * m[4]) * invDet;
		
		r[3] =  (m[5] * m[6] - m[3] * m[8]) * invDet;
		r[4] =  (m[0] * m[8] - m[2] * m[6]) * invDet;
		r[5] =  (m[2] * m[3] - m[0] * m[5]) * invDet;

		r[6] =  (m[3] * m[7] - m[4] * m[6]) * invDet;
		r[7] =  (m[1] * m[6] - m[0] * m[7]) * invDet;
		r[8] =  (m[0] * m[4] - m[1] * m[3]) * invDet;

		for (int i = 0; i < 9; ++i) {
			m[i] = r[i];
		}
		return true;
	}
	
	template <typename T>
	const T* AffineTransform<T>::Data() const
	{
		return m;
	}
	
	template <typename T>
	AffineTransform<T>& 
	AffineTransform<T>::operator=(const AffineTransform<T>& rhs)
	{
		if (this != &rhs)
		{
			for (int i = 0; i < 9; ++i)	{
				m[i] = rhs.m[i];
			}
		}
		return *this;
	}
	
	template <typename T>
	AffineTransform<T>& 
	AffineTransform<T>::operator*=(const AffineTransform<T>& rhsTransform)
	{
		PostMultiply(rhsTransform);
		return *this;
	}

	template class AffineTransform<float>;
	template class AffineTransform<double>;

}
