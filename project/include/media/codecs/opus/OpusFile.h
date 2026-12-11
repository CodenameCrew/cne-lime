#pragma once

#include <opusfile.h>
#include <utils/Bytes.h>

namespace lime
{

	class OpusFile
	{
	  public:
		static OggOpusFile *FromBytes(Bytes *bytes);
		static OggOpusFile *FromFile(const char *path);
	};

} // namespace lime