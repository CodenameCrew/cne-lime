#pragma once

#include <hx/CFFIPrime.h>
#include <utils/Bytes.h>

namespace lime
{

	struct ArrayBufferView
	{
		hl_type *t;
		value object;
		Bytes *buffer;
		int byteLength;
		int length;

		ArrayBufferView();
		ArrayBufferView(value arrayBufferView);
		~ArrayBufferView();

		void Resize(int size);
	};

} // namespace lime