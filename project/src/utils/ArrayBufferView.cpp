#include <utils/ArrayBufferView.h>

namespace lime
{

	ArrayBufferView::ArrayBufferView()
	{
		buffer = new Bytes();
		byteLength = 0;
		length = 0;
	}

	ArrayBufferView::ArrayBufferView(value arrayBufferView)
	{
		object = arrayBufferView;
		buffer = new Bytes(val_field(arrayBufferView, val_id("buffer")));
		byteLength = val_int(val_field(arrayBufferView, val_id("byteLength")));
		length = val_int(val_field(arrayBufferView, val_id("length")));
	}

	ArrayBufferView::~ArrayBufferView()
	{
		#ifndef LIME_HASHLINK
		if (object)
		{
			alloc_field(object, val_id("byteLength"), alloc_int(byteLength));
			alloc_field(object, val_id("length"), alloc_int(length));
		}
		#endif

		delete buffer;
	}

	void ArrayBufferView::Resize(int size)
	{
		buffer->Resize(size);
		byteLength = size;
		length = size;
	}

} // namespace lime