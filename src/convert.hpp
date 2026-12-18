#pragma once
#include <optional>
#include "windlg/lib.hpp"

namespace convert {

	std::expected<void, std::wstring> to_wav(
		wd::StrView lamePath,
		wd::StrView flacPath,
		wd::StrView srcFile,
		std::optional<wd::StrView> destFolder,
		bool delSrc);

	std::expected<void, std::wstring> to_flac(
		wd::StrView lamePath,
		wd::StrView flacPath,
		wd::StrView srcFile,
		std::optional<wd::StrView> destFolder,
		bool delSrc,
		wd::StrView quality);

	std::expected<void, std::wstring> to_mp3(
		wd::StrView lamePath,
		wd::StrView flacPath,
		wd::StrView srcFile,
		std::optional<wd::StrView> destFolder,
		bool delSrc,
		wd::StrView quality,
		bool isVbr);

}
