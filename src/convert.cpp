#include "convert.hpp"
namespace str = lib::str;
using lib::Opt;
using lib::Res;
using lib::Str;
using lib::StrVw;

static Res<void> exec_and_delete(StrVw cmdLine, StrVw srcFile, bool delSrc) {
#ifdef _DEBUG
	// Debug summary of operations about to be performed.
	str::fmt(L"RUNNING:\n%s", cmdLine).dbg();
	if (delSrc)
		str::fmt(L"...AND DELETING:\n%s", srcFile).dbg();
#endif

	lib::run_cmd_sync(cmdLine);
	if (delSrc) {
		if (!DeleteFileW(srcFile.ptr())) [[unlikely]] {
			const DWORD err = GetLastError();
			return lib::make_err<void>(
				str::fmt(L"Failed to delete file:\n%s\n", srcFile) + str::fmt_err(err, true));
		}
	}
	return lib::make_ok<void>();
}

struct TypeCheck final {
	explicit TypeCheck(StrVw file) {
		isWav  = file.ends_with_i(L".wav");
		isFlac = file.ends_with_i(L".flac");
		isMp3  = file.ends_with_i(L".mp3");
	}
	bool isWav=false, isFlac=false, isMp3=false;
};

Res<void> convert::to_wav(
	StrVw lamePath,
	StrVw flacPath,
	StrVw srcFile,
	Opt<StrVw> destFolder,
	bool delSrc)
{
	Opt<Str> destFolder2 = lib::make_none<Str>();
	if (destFolder && !lib::file::dir_from(srcFile).eq_i(destFolder.val_ref())) // different dir from src?
		destFolder2 = lib::make_opt<Str>(destFolder.val_ref());

	const TypeCheck srcFileType{srcFile};
	Str cmdLine{};

	if (srcFileType.isMp3) {
		cmdLine = str::fmt(L"\"%s\" --decode \"%s\"", lamePath, srcFile);
	} else if (srcFileType.isFlac) {
		cmdLine = str::fmt(L"\"%s\" -d \"%s\"", flacPath, srcFile);
		if (destFolder2) {
			cmdLine.append(L" -o"); // different destination folder requires flag
		}
	} else [[unlikely]] {
		return lib::make_err<void>(str::fmt(L"Nonsense conversion from WAV to WAV:\n%s", srcFile));
	}

	if (destFolder2) { // different destination folder
		Str destWavPath = lib::file::remove_ext(srcFile) + L".wav";
		cmdLine.append( str::fmt(L" \"%s\\%s\"", destFolder2.val_ref(), lib::file::filename_from(destWavPath)) );
	}

	return exec_and_delete(cmdLine, srcFile, delSrc);
}

Res<void> convert::to_flac(
	StrVw lamePath,
	StrVw flacPath,
	StrVw srcFile,
	Opt<StrVw> destFolder,
	bool delSrc,
	StrVw quality)
{
	Opt<Str> destFolder2 = lib::make_none<Str>();
	if (destFolder && !lib::file::dir_from(srcFile).eq_i(destFolder.val_ref())) // different dir from src?
		destFolder2 = destFolder.map_move<Str>([](StrVw &&s) { return s; });

	const TypeCheck srcFileType{srcFile};
	Str srcFile2{srcFile};

	if (srcFileType.isMp3 || srcFileType.isFlac) { // needs intermediary WAV conversion
		Opt<StrVw> vwDestFolder2 = destFolder2.map_ref<StrVw>([](const Str &s) { return s; });

		if (srcFileType.isMp3) { // MP3 to FLAC
			to_wav(lamePath, flacPath, srcFile2, vwDestFolder2, delSrc); // send WAV straight to new folder, if any
		} else if (srcFileType.isFlac) { // FLAC to FLAC
			to_wav(lamePath, flacPath, srcFile2, vwDestFolder2, // send WAV straight to new folder, if any
				destFolder2 ? delSrc : true); // if same destination folder, then delete FLAC (will be replaced)
		}

		if (destFolder2) { // different destination folder
			srcFile2 = str::fmt(L"%s\\%s", destFolder2.val_ref(), lib::file::filename_from(srcFile2));
			destFolder2 = lib::make_none<Str>();
		}
		srcFile2 = lib::file::remove_ext(srcFile2) + L".wav"; // our source is now a WAV
		delSrc = true; // delete intermediary WAV
	} else if (!srcFileType.isFlac && !srcFileType.isWav) [[unlikely]] {
		return lib::make_err<void>(str::fmt(L"Not a FLAC/WAV:\n%s", srcFile));
	}

	Str cmdLine = str::fmt(L"\"%s\" -%s -V --no-seektable \"%s\"", flacPath, quality, srcFile2);

	if (destFolder2) { // different destination folder
		Str destFlacPath{srcFile2};
		srcFile2 = lib::file::remove_ext(srcFile2) + L".flac";
		cmdLine.append( str::fmt(L" -o \"%s\\%s\"", destFolder2.val_ref(), lib::file::filename_from(destFlacPath)) );
	}

	return exec_and_delete(cmdLine, srcFile2, delSrc);
}

Res<void> convert::to_mp3(
	StrVw lamePath,
	StrVw flacPath,
	StrVw srcFile,
	Opt<StrVw> destFolder,
	bool delSrc,
	StrVw quality,
	bool isVbr)
{
	Opt<Str> destFolder2 = lib::make_none<Str>();
	if (destFolder && !lib::file::dir_from(srcFile).eq_i(destFolder.val_ref())) // different dir from src?
		destFolder2 = destFolder.map_move<Str>([](StrVw &&s) { return s; });

	const TypeCheck srcFileType{srcFile};
	Str srcFile2{srcFile};

	if (srcFileType.isFlac || srcFileType.isMp3) { // needs intermediary WAV conversion
		Opt<StrVw> vwDestFolder2 = destFolder2.map_ref<StrVw>([](const Str &s) { return s; });

		if (srcFileType.isFlac) { // FLAC to MP3
			to_wav(lamePath, flacPath, srcFile2, vwDestFolder2, delSrc); // send WAV straight to new folder, if any
		} else if (srcFileType.isMp3) { // MP3 to MP3
			to_wav(lamePath, flacPath, srcFile2, vwDestFolder2, // send WAV straight to new folder, if any
				destFolder2 ? delSrc : true); // if same destination folder, then delete MP3 (will be replaced)
		}

		if (destFolder2) { // different destination folder
			srcFile2 = str::fmt(L"%s\\%s", destFolder2.val_ref(), lib::file::filename_from(srcFile2));
			destFolder2 = lib::make_none<Str>();
		}
		srcFile2 = lib::file::remove_ext(srcFile2) + L".wav"; // our source is now a WAV
		delSrc = true; // delete intermediary WAV
	} else if (!srcFileType.isFlac && !srcFileType.isMp3 && !srcFileType.isWav) [[unlikely]] {
		return lib::make_err<void>(str::fmt(L"Not a FLAC/MP3/WAV\n%s", srcFile));
	}

	Str cmdLine = str::fmt(L"\"%s\" -%s%s --noreplaygain \"%s\"",
		lamePath, (isVbr ? L"V" : L"b"), quality, srcFile2);

	if (destFolder2) { // different destination folder
		Str destMp3Path{srcFile2};
		srcFile2 = lib::file::remove_ext(srcFile2) + L".mp3";
		cmdLine.append( str::fmt(L" \"%s\\%s\"", destFolder2.val_ref(), lib::file::filename_from(destMp3Path)) );
	}

	return exec_and_delete(cmdLine, srcFile2, delSrc);
}
