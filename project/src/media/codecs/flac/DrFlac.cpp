#include <media/codecs/flac/DrFlac.h>
#include <utils/File.h>


namespace lime {


	static size_t DrFlac_FileRead (void* pUserData, void* pBufferOut, size_t bytesToRead) {

		return ((File*) pUserData)->Read (pBufferOut, bytesToRead);

	}


	static drflac_bool32 DrFlac_FileSeek (void* pUserData, int offset, drflac_seek_origin origin) {

		switch (origin) {

			case DRFLAC_SEEK_SET:
				return ((File*) pUserData)->Seek (offset, SEEK_SET) < 0 ? DRFLAC_FALSE : DRFLAC_TRUE;

			case DRFLAC_SEEK_CUR:
				return ((File*) pUserData)->Seek (offset, SEEK_CUR) < 0 ? DRFLAC_FALSE : DRFLAC_TRUE;

			case DRFLAC_SEEK_END:
				return ((File*) pUserData)->Seek (offset, SEEK_END) < 0 ? DRFLAC_FALSE : DRFLAC_TRUE;

		}

		return DRFLAC_FALSE;

	}


	static drflac_bool32 DrFlac_FileTell (void* pUserData, drflac_int64* pCursor) {

		(*pCursor) = ((File*) pUserData)->Tell ();
		return DRFLAC_TRUE;

	}


	drflac* DrFlac::FromBytes (Bytes* bytes) {

		File* file = new File (bytes);

		if (!file->handle) {

			delete file;
			return 0;

		}

		drflac* pFlac = drflac_open (DrFlac_FileRead, DrFlac_FileSeek, DrFlac_FileTell, file, NULL);

		if (!pFlac) {

			file->Close ();
			delete file;
			delete pFlac;

			return 0;

		}

		return pFlac;

	}


	drflac* DrFlac::FromFile (const char* path) {

		File* file = new File (path, "rb");

		if (!file->handle) {

			delete file;
			return 0;

		}

		drflac* pFlac = drflac_open (DrFlac_FileRead, DrFlac_FileSeek, DrFlac_FileTell, file, NULL);

		if (!pFlac) {

			file->Close ();
			delete file;
			delete pFlac;

			return 0;

		}

		return pFlac;

	}


	void DrFlac::Close (drflac* pFlac) {

		if (!pFlac) return;

		if (pFlac->bs.onRead == DrFlac_FileRead) {

			File* file = (File*) pFlac->bs.pUserData;
			if (file) {

				file->Close ();
				delete file;

			}

		}

		drflac_close (pFlac);

	}


}