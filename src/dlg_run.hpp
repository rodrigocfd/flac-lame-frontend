#pragma once
#include "lib/lib.hpp"
#include <ShObjIdl.h>
#include "ids.hpp"

class DlgRun final : public lib::ui::BaseDialog {
public:
	enum class Target { mp3, flac, wav };

	struct Opts final {
		const lib::Str lamePath, flacPath;
		const lib::Vec<lib::Str> files;
		const lib::Opt<lib::Str> destFolder;
		const Target target;
		const bool delSrc;
		const bool isVbr;
		const lib::Str quality;
		const size_t numThreads;
	};

	explicit DlgRun(Opts &&opts) :
		BaseDialog{id::DLG_RUN}, _opts{lib::move(opts)}, _taskbar{},
			_mutex{}, _idxNextFile{0}, _numFilesDone{0}, _watch{} { }

private:
	bool on_init_dialog() override;
	void on_close() override;

	void next_file_async();
	void visual_progress(size_t numFilesDone);

	lib::ui::Static      _lblStatus{this, id::LBL_STATUS};
	lib::ui::ProgressBar _proStatus{this, id::PRO_STATUS};

	Opts _opts;
	lib::ComPtr<ITaskbarList3> _taskbar;
	lib::Mutex _mutex;
	size_t _idxNextFile, _numFilesDone;
	lib::StopWatch _watch;
};
