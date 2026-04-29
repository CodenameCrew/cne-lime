#include <media/codecs/mp3/DrMp3.h>
#include <utils/File.h>


namespace lime {


	static size_t DrMp3_FileRead (void* pUserData, void* pBufferOut, size_t bytesToRead) {

		return ((File*) pUserData)->Read (pBufferOut, bytesToRead);

	}


	static drmp3_bool32 DrMp3_FileSeek (void* pUserData, int offset, drmp3_seek_origin origin) {

		switch (origin) {

			case DRMP3_SEEK_SET:
				return ((File*) pUserData)->Seek (offset, SEEK_SET) < 0 ? DRMP3_FALSE : DRMP3_TRUE;

			case DRMP3_SEEK_CUR:
				return ((File*) pUserData)->Seek (offset, SEEK_CUR) < 0 ? DRMP3_FALSE : DRMP3_TRUE;

			case DRMP3_SEEK_END:
				return ((File*) pUserData)->Seek (offset, SEEK_END) < 0 ? DRMP3_FALSE : DRMP3_TRUE;

		}

		return DRMP3_FALSE;

	}


	static drmp3_bool32 DrMp3_FileTell (void* pUserData, drmp3_int64* pCursor) {

		(*pCursor) = ((File*) pUserData)->Tell ();

		return DRMP3_TRUE;

	}


	drmp3* DrMp3::FromBytes (Bytes* bytes) {

		File* file = new File (bytes);

		if (!file->handle) {

			delete file;
			return 0;

		}

		drmp3* pMp3 = new drmp3;
		memset (pMp3, 0, sizeof (drmp3));

		if (drmp3_init (pMp3, DrMp3_FileRead, DrMp3_FileSeek, DrMp3_FileTell, NULL, file, NULL) == DRMP3_FALSE) {

			file->Close ();
			delete file;
			delete pMp3;

			return 0;

		}

		return pMp3;

	}


	drmp3* DrMp3::FromFile (const char* path) {

		File* file = new File (path, "rb");

		if (!file->handle) {

			delete file;
			return 0;

		}

		drmp3* pMp3 = new drmp3;
		memset (pMp3, 0, sizeof (drmp3));

		if (drmp3_init (pMp3, DrMp3_FileRead, DrMp3_FileSeek, DrMp3_FileTell, NULL, file, NULL) == DRMP3_FALSE) {

			file->Close ();
			delete file;
			delete pMp3;

			return 0;

		}

		return pMp3;

	}


	void DrMp3::Close (drmp3* pMp3) {

		if (!pMp3) return;

		if (pMp3->onRead == DrMp3_FileRead) {

			File* file = (File*) pMp3->pUserData;
			if (file) {

				file->Close ();
				delete file;

			}

		}

		drmp3_uninit (pMp3);

	}


}