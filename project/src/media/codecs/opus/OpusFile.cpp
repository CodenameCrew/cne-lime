#include <media/codecs/opus/OpusFile.h>
#include <utils/File.h>


namespace lime {


	static int OpusFile_FileRead (File* file, void* dest, int bytesToRead) {

		return (int)file->Read (dest, bytesToRead);

	}


	static int OpusFile_FileSeek (File* file, opus_int64 offset, int whence) {

		return file->Seek (offset, whence) < 0 ? -1 : 0;

	}


	static opus_int64 OpusFile_FileTell (File* file) {

		return (opus_int64)file->Tell ();

	}


	static int OpusFile_FileClose (File* file) {

		int result = (int)file->Close ();

		delete file;

		return result;

	}


	static OpusFileCallbacks OPUS_FILE_FILE_CALLBACKS = {

		(int (*)(void *, unsigned char *, int)) OpusFile_FileRead,
		(int (*)(void *, opus_int64, int)) OpusFile_FileSeek,
		(opus_int64 (*)(void *)) OpusFile_FileTell,
		(int (*)(void *)) OpusFile_FileClose

	};


	OggOpusFile* OpusFile::FromBytes (Bytes* bytes) {

		File* file = new File (bytes);

		if (!file->handle) {

			delete file;

			return 0;

		}

		OggOpusFile* opusFile = op_open_callbacks (file, &OPUS_FILE_FILE_CALLBACKS, NULL, 0, NULL);

		if (!opusFile) {

			file->Close();
			delete file;

			return 0;

		}

		return opusFile;

	}


	OggOpusFile* OpusFile::FromFile (const char* path) {

		File* file = new File (path, "rb");

		if (!file->handle) {

			delete file;

			return 0;

		}

		OggOpusFile* opusFile = op_open_callbacks (file, &OPUS_FILE_FILE_CALLBACKS, NULL, 0, NULL);

		if (!opusFile) {

			file->Close();
			delete file;

			return 0;

		}

		return opusFile;

	}


}