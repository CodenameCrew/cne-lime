#pragma once

#include <system/CFFI.h>

namespace lime
{
	struct Bytes
	{
		hl_type *t;
		value object;
		unsigned char *b;
		int length;

		Bytes();
		Bytes(value bytes);
		~Bytes();

		void Resize(int size);
		void Refresh();

		unsigned char *Data();
		int Size();

	private:
		void Load();
		void Release();
		void AttachRoot();
		void DetachRoot();
		value Current() const;

		void *root;
	};

} // namespace lime
