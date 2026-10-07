#pragma once
#include "lib/lib.hpp"

namespace convert {

	lib::Res<void> to_wav(
		lib::StrVw lamePath,
		lib::StrVw flacPath,
		lib::StrVw srcFile,
		lib::Opt<lib::StrVw> destFolder,
		bool delSrc);

	lib::Res<void> to_flac(
		lib::StrVw lamePath,
		lib::StrVw flacPath,
		lib::StrVw srcFile,
		lib::Opt<lib::StrVw> destFolder,
		bool delSrc,
		lib::StrVw quality);

	lib::Res<void> to_mp3(
		lib::StrVw lamePath,
		lib::StrVw flacPath,
		lib::StrVw srcFile,
		lib::Opt<lib::StrVw> destFolder,
		bool delSrc,
		lib::StrVw quality,
		bool isVbr);

}
