#include <utils/Bytes.h>

namespace lime
{

	// stolen from lime 8.4.0
	static char borrowedMarker;
	#define BORROWED_TYPE ((hl_type*)&borrowedMarker)

	Bytes::Bytes() : t(0), object(0), b(0), length(0), root(0) {}

	Bytes::Bytes(value bytes) : t(0), object(0), b(0), length(0), root(0)
	{
		if (val_is_null(bytes))
		{
			return;
		}

		t = BORROWED_TYPE;
		object = bytes;

		Load();
		AttachRoot();
	}

	Bytes::~Bytes()
	{
		Release();
	}

	void Bytes::Load()
	{
		value bVal = val_field(object, val_id("b"));
		length = val_int(val_field(object, val_id("length")));

		if (val_is_string(bVal))
		{
			b = (unsigned char *)val_string(bVal);
		}
		else
		{
			b = (unsigned char *)buffer_data(val_to_buffer(bVal));
		}
	}

	value Bytes::Current() const
	{
		if (!root)
		{
			return object;
		}

#ifdef LIME_HASHLINK
		return *(value *)root;
#else
		return ((AutoGCRoot *)root)->get();
#endif
	}

	void Bytes::AttachRoot()
	{
		if (root || !object)
		{
			return;
		}

#ifdef LIME_HASHLINK
		value *slot = (value *)malloc(sizeof(value));
		*slot = object;
		hl_add_root(slot);
		root = slot;
#else
		root = new AutoGCRoot(object);
#endif
	}

	void Bytes::DetachRoot()
	{
		if (!root)
		{
			return;
		}

#ifdef LIME_HASHLINK
		hl_remove_root(root);
		free(root);
#else
		delete (AutoGCRoot *)root;
#endif

		root = 0;
	}

	void Bytes::Release()
	{
		if (t != BORROWED_TYPE && b)
		{
			free(b);
		}

		DetachRoot();

		t = 0;
		object = 0;
		b = 0;
		length = 0;
	}

	void Bytes::Refresh()
	{
		#ifndef LIME_HASHLINK
		if (t != BORROWED_TYPE)
		{
			return;
		}

		object = Current();
		Load();
		#endif
	}

	unsigned char *Bytes::Data()
	{
		Refresh();
		return b;
	}

	int Bytes::Size()
	{
		Refresh();
		return length;
	}

	void Bytes::Resize(int size)
	{
		if (t == BORROWED_TYPE)
		{
			Refresh();

			if (size == length)
			{
				return;
			}

#ifdef LIME_HASHLINK
			vbyte *fresh = hl_alloc_bytes(size > 0 ? size : 1);

			int len = (b && length > 0) ? (length < size ? length : size) : 0;

			if (len > 0)
			{
				memcpy(fresh, b, len);
			}

			if (size > len)
			{
				memset(fresh + len, 0, size - len);
			}

			value obj = Current();
			hl_dyn_setp(obj, hl_hash_utf8("b"), &hlt_bytes, fresh);
			hl_dyn_seti(obj, hl_hash_utf8("length"), &hlt_i32, size);

			b = (unsigned char *)fresh;
			length = size;
#else
			value obj = Current();
			value bVal = val_field(obj, val_id("b"));

			if (val_is_string(bVal))
			{
				value fresh = alloc_raw_string(size);

				alloc_field(obj/*Current()*/, val_id("b"), fresh);
				b = (unsigned char *)val_string(bVal);
			}
			else
			{
				buffer buf = val_to_buffer(bVal);

				buffer_set_size(buf, size);
				b = (unsigned char *)buffer_data(buf);
			}

			alloc_field(obj/*Current()*/, val_id("length"), alloc_int(size));

			object = obj/*Current()*/;
#endif

			return;
		}

		if (size <= 0)
		{
			if (b)
			{
				free(b);
			}

			b = 0;
			length = 0;
			return;
		}

		if (size == length && b)
		{
			return;
		}

		unsigned char *data = (unsigned char *)realloc(b, size);

		if (!data)
		{
			return;
		}

		if (size > length)
		{
			memset(data + length, 0, size - length);
		}

		b = data;
		length = size;
	}

} // namespace lime
