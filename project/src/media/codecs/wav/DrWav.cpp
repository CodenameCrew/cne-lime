#include <media/codecs/wav/DrWav.h>
#include <utils/File.h>


namespace lime {


	static size_t DrWav_FileRead (void* pUserData, void* pBufferOut, size_t bytesToRead) {

		return ((File*) pUserData)->Read (pBufferOut, bytesToRead);

	}


	static drwav_bool32 DrWav_FileSeek (void* pUserData, int offset, drwav_seek_origin origin) {

		switch (origin) {

			case DRWAV_SEEK_SET:
				return ((File*) pUserData)->Seek (offset, SEEK_SET) < 0 ? DRWAV_FALSE : DRWAV_TRUE;

			case DRWAV_SEEK_CUR:
				return ((File*) pUserData)->Seek (offset, SEEK_CUR) < 0 ? DRWAV_FALSE : DRWAV_TRUE;

			case DRWAV_SEEK_END:
				return ((File*) pUserData)->Seek (offset, SEEK_END) < 0 ? DRWAV_FALSE : DRWAV_TRUE;

		}

		return DRWAV_FALSE;

	}


	static drwav_bool32 DrWav_FileTell (void* pUserData, drwav_int64* pCursor) {

		(*pCursor) = ((File*) pUserData)->Tell ();

		return DRWAV_TRUE;

	}


	drwav* DrWav::FromBytes (Bytes* bytes) {

		File* file = new File (bytes);

		if (!file->handle) {

			delete file;
			return 0;

		}

		drwav* pWav = new drwav;
		memset (pWav, 0, sizeof (drwav));

		if (drwav_init (pWav, DrWav_FileRead, DrWav_FileSeek, DrWav_FileTell, file, NULL) == DRWAV_FALSE) {

			file->Close ();
			delete file;
			delete pWav;

			return 0;

		}

		return pWav;

	}


	drwav* DrWav::FromFile (const char* path) {

		File* file = new File (path, "rb");

		if (!file->handle) {

			delete file;
			return 0;

		}

		drwav* pWav = new drwav;
		memset (pWav, 0, sizeof (drwav));

		if (drwav_init (pWav, DrWav_FileRead, DrWav_FileSeek, DrWav_FileTell, file, NULL) == DRWAV_FALSE) {

			file->Close ();
			delete file;
			delete pWav;

			return 0;

		}

		return pWav;

	}


	void DrWav::Close (drwav* pWav) {

		if (!pWav) return;

		if (pWav->onRead == DrWav_FileRead) {

			File* file = (File*) pWav->pUserData;
			if (file) {

				file->Close ();
				delete file;

			}

		}

		drwav_uninit (pWav);

	}


}