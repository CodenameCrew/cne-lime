#include <utils/Bytes.h>

namespace lime
{

	// stolen from lime 8.4.0
	static char borrowedMarker;
	#define BORROWED_TYPE ((hl_type*)&borrowedMarker)

	Bytes::Bytes()
	{
		t = 0;
		b = 0;
		length = 0;
		object = 0;
	}

	Bytes::Bytes(value bytes)
	{
		t = BORROWED_TYPE;

		value bVal = val_field(bytes, val_id("b"));

		if (val_is_string(bVal))
		{
			b = (unsigned char *)val_string(bVal);
		}
		else
		{
			b = (unsigned char *)buffer_data(val_to_buffer(bVal));
		}

		length = val_int(val_field(bytes, val_id("length")));
		object = bytes;
	}

	Bytes::~Bytes()
	{
		if (t != BORROWED_TYPE)
		{
			free(b);
		}
	}

	void Bytes::Resize(int size)
	{
		if (t == BORROWED_TYPE)
		{
			b = (unsigned char *)realloc(b, size);
			length = size;

			return;
		}

		#ifdef LIME_HASHLINK
		if (size == length)
		{
			return;
		}

		vbyte *fresh = hl_alloc_bytes(size);

		int len = length < size ? length : size;

		if (len > 0)
		{
			memcpy(fresh, b, len);
		}

		if (size > len)
		{
			memset(fresh + len, 0, size - len);
		}

		b = (unsigned char *)fresh;
		length = size;
		#else
		value bVal = val_field(object, val_id("b"));

		if (val_is_string(bVal))
		{
			if (val_int(val_field(object, val_id("length"))) == size)
			{
				b = (unsigned char *)val_string(bVal);
			}
			else
			{
				value fresh = alloc_raw_string(size);

				b = (unsigned char *)val_string(fresh);

				alloc_field(object, val_id("b"), fresh);
			}
		}
		else
		{
			buffer buf = val_to_buffer(bVal);

			buffer_set_size(buf, size);

			b = (unsigned char *)buffer_data(buf);
		}

		alloc_field(object, val_id("length"), alloc_int(size));

		length = size;
		#endif
	}

} // namespace lime