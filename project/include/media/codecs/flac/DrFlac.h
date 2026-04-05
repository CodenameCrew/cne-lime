#pragma once


#include <utils/Bytes.h>
#include <dr_flac.h>


namespace lime {


	class DrFlac {


		public:

			static drflac* FromBytes (Bytes* bytes);
			static drflac* FromFile (const char* path);
			static void Close (drflac* pFlac);


	};


}