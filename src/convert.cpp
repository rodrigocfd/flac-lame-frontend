#include "convert.hpp"
using std::expected;
using std::optional;
using std::unexpected;
using std::wstring;
namespace path = wd::path;
namespace str = wd::str;

static expected<void, wstring> exec_and_delete(wd::StrView cmdLine, wd::StrView srcFile, bool delSrc) {
#ifdef _DEBUG
	// Debug summary of operations about to be performed.
	wd::dbg(L"RUNNING:\n%s", cmdLine);
	if (delSrc)
		wd::dbg(L"...AND DELETING:\n%s", srcFile);
#endif

	if (auto res = wd::run_cmd_sync(cmdLine); !res) [[unlikely]] {
		return unexpected{str::fmt(
			L"CreateProcess failed:\n%s\n\n%s",
			cmdLine, str::fmt_err(res.error(), true)) };
	}

	if (delSrc) {
		if (!DeleteFileW(srcFile.c_str())) [[unlikely]] {
			return unexpected{str::fmt(
				L"DeleteFile failed:\n%s\n\n%s",
				srcFile, str::fmt_err(GetLastError(), true)) };
		}
	}
	return {};
}

struct TypeCheck final {
	explicit TypeCheck(wd::StrView file) {
		wstring fileUp{file.sv()};
		str::to_upper(fileUp);
		isWav  = fileUp.ends_with(L".WAV");
		isFlac = fileUp.ends_with(L".FLAC");
		isMp3  = fileUp.ends_with(L".MP3");
	}
	bool isWav=false, isFlac=false, isMp3=false;
};

expected<void, wstring> convert::to_wav(
	wd::StrView lamePath,
	wd::StrView flacPath,
	wd::StrView srcFile,
	optional<wd::StrView> destFolder,
	bool delSrc)
{
	optional<wstring> destFolder2{};
	if (destFolder.has_value() && !str::eq_i(wd::path::dir_from(srcFile), destFolder.value())) // different dir from src?
		destFolder2.emplace(destFolder.value().sv());

	const TypeCheck srcFileType{srcFile};
	wstring cmdLine{};

	if (srcFileType.isMp3) {
		cmdLine = str::fmt(L"\"%s\" --decode \"%s\"", lamePath, srcFile);
	} else if (srcFileType.isFlac) {
		cmdLine = str::fmt(L"\"%s\" -d \"%s\"", flacPath, srcFile);
		if (destFolder2.has_value()) {
			cmdLine.append(L" -o"); // different destination folder requires flag
		}
	} else {
		return unexpected{str::fmt(L"Nonsense conversion from WAV to WAV:\n%s", srcFile)};
	}

	if (destFolder2.has_value()) { // different destination folder
		wstring destWavPath = path::remove_ext(srcFile) + L".wav";
		cmdLine.append( str::fmt(L" \"%s\\%s\"", destFolder2.value(), path::filename_from(destWavPath)) );
	}

	return exec_and_delete(cmdLine, srcFile, delSrc);
}

expected<void, wstring> convert::to_flac(
	wd::StrView lamePath,
	wd::StrView flacPath,
	wd::StrView srcFile,
	optional<wd::StrView> destFolder,
	bool delSrc,
	wd::StrView quality)
{
	optional<wstring> destFolder2{};
	if (destFolder.has_value() && !str::eq_i(path::dir_from(srcFile), destFolder.value())) // different dir from src?
		destFolder2.emplace(destFolder.value().sv());

	const TypeCheck srcFileType{srcFile};
	wstring srcFile2{srcFile.sv()};

	if (srcFileType.isMp3 || srcFileType.isFlac) { // needs intermediary WAV conversion
		if (srcFileType.isMp3) { // MP3 to FLAC
			if (auto res = to_wav(lamePath, flacPath, srcFile2, destFolder2, delSrc); !res) [[unlikely]] { // send WAV straight to new folder, if any
				return res;
			}
		} else if (srcFileType.isFlac) { // FLAC to FLAC
			auto res = to_wav(lamePath, flacPath, srcFile2, destFolder2, // send WAV straight to new folder, if any
				destFolder2.has_value() ? delSrc : true); // if same destination folder, then delete FLAC (will be replaced)
			if (!res) [[unlikely]] {
				return res;
			}
		}

		if (destFolder2.has_value()) { // different destination folder
			srcFile2 = str::fmt(L"%s\\%s", destFolder2.value(), path::filename_from(srcFile2));
			destFolder2 = std::nullopt;
		}
		srcFile2 = path::remove_ext(srcFile2) + L".wav"; // our source is now a WAV
		delSrc = true; // delete intermediary WAV
	} else if (!srcFileType.isFlac && !srcFileType.isWav) {
		return unexpected{str::fmt(L"Not a FLAC/WAV:\n%s", srcFile)};
	}

	wstring cmdLine = wd::str::fmt(L"\"%s\" -%s -V --no-seektable \"%s\"", flacPath, quality, srcFile2);

	if (destFolder2.has_value()) { // different destination folder
		wstring destFlacPath{srcFile2};
		srcFile2 = path::remove_ext(srcFile2) + L".flac";
		cmdLine.append( str::fmt(L" -o \"%s\\%s\"", destFolder2.value(), path::filename_from(destFlacPath)) );
	}

	return exec_and_delete(cmdLine, srcFile2, delSrc);
}

expected<void, wstring> convert::to_mp3(
	wd::StrView lamePath,
	wd::StrView flacPath,
	wd::StrView srcFile,
	optional<wd::StrView> destFolder,
	bool delSrc,
	wd::StrView quality,
	bool isVbr)
{
	optional<wstring> destFolder2{};
	if (destFolder.has_value() && !str::eq_i(path::dir_from(srcFile), destFolder.value())) // different dir from src?
		destFolder2.emplace(destFolder.value().sv());

	const TypeCheck srcFileType{srcFile};
	wstring srcFile2{srcFile.sv()};

	if (srcFileType.isFlac || srcFileType.isMp3) { // needs intermediary WAV conversion
		if (srcFileType.isFlac) { // FLAC to MP3
			if (auto res = to_wav(lamePath, flacPath, srcFile2, destFolder2, delSrc); !res) [[unlikely]] { // send WAV straight to new folder, if any
				return res;
			}
		} else if (srcFileType.isMp3) { // MP3 to MP3
			auto res = to_wav(lamePath, flacPath, srcFile2, destFolder2, // send WAV straight to new folder, if any
				destFolder2.has_value() ? delSrc : true); // if same destination folder, then delete MP3 (will be replaced)
			if (!res) [[unlikely]] {
				return res;
			}
		}

		if (destFolder2.has_value()) { // different destination folder
			srcFile2 = str::fmt(L"%s\\%s", destFolder2.value(), path::filename_from(srcFile2));
			destFolder2 = std::nullopt;
		}
		srcFile2 = path::remove_ext(srcFile2) + L".wav"; // our source is now a WAV
		delSrc = true; // delete intermediary WAV
	} else if (!srcFileType.isFlac && !srcFileType.isMp3 && !srcFileType.isWav) {
		return unexpected{str::fmt(L"Not a FLAC/MP3/WAV\n%s", srcFile)};
	}

	wstring cmdLine = str::fmt(L"\"%s\" -%s%s --noreplaygain \"%s\"",
		lamePath, (isVbr ? L"V" : L"b"), quality, srcFile2);

	if (destFolder2.has_value()) { // different destination folder
		wstring destMp3Path{srcFile2};
		srcFile2 = path::remove_ext(srcFile2) + L".mp3";
		cmdLine.append( str::fmt(L" \"%s\\%s\"", destFolder2.value(), path::filename_from(destMp3Path)) );
	}

	return exec_and_delete(cmdLine, srcFile2, delSrc);
}
