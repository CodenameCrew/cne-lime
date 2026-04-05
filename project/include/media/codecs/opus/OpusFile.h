#pragma once


#include <utils/Bytes.h>
#include <opusfile.h>


namespace lime {


	class OpusFile {


		public:


			static OggOpusFile* FromBytes (Bytes* bytes);
			static OggOpusFile* FromFile (const char* path);


	};


}