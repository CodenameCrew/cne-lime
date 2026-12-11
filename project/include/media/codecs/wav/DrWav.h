#pragma once

#include <dr_wav.h>
#include <utils/Bytes.h>

namespace lime
{

	class DrWav
	{
	  public:
		static drwav *FromBytes(Bytes *bytes);
		static drwav *FromFile(const char *path);
		static void Close(drwav *pWav);
	};

} // namespace lime