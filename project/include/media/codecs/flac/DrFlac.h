#pragma once

#include <dr_flac.h>
#include <utils/Bytes.h>

namespace lime
{

	class DrFlac
	{
	  public:
		static drflac *FromBytes(Bytes *bytes);
		static drflac *FromFile(const char *path);
		static void Close(drflac *pFlac);
	};

} // namespace lime