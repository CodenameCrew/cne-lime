#pragma once

#include <graphics/PixelFormat.h>
#include <system/Endian.h>
#include <stdint.h>

namespace lime
{

	extern int __alpha16[0xFF + 1];
	extern int __clamp[0xFF + 0xFF + 1];

	struct RGBA
	{
		RGBA();
		RGBA(int32_t rgba);
		RGBA(unsigned char r, unsigned char g, unsigned char b, unsigned char a);

		int32_t Get();

		void MultiplyAlpha();
		void UnmultiplyAlpha();

		void ReadUInt8(const unsigned char *data, int offset, PixelFormat format, bool premultiplied, Endian endian);
		void WriteUInt8(unsigned char *data, int offset, PixelFormat format, bool premultiplied);

		inline void Set(unsigned char r, unsigned char g, unsigned char b, unsigned char a)
		{
			this->r = r;
			this->g = g;
			this->b = b;
			this->a = a;
		}

		inline bool operator==(RGBA &rgba) { return (a == rgba.a && r == rgba.r && g == rgba.g && b == rgba.b); }

		unsigned char r;
		unsigned char g;
		unsigned char b;
		unsigned char a;
	};

} // namespace lime
