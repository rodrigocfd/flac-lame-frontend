#pragma once
#include <atomic>
#include <mutex>
#include <optional>
#include "windlg/lib.h"
#include <ShObjIdl.h>
#include "ids.h"

class DlgRun final : public wd::ui::BaseDialog {
public:
	enum class Target { mp3, flac, wav };

	struct Opts final {
		const std::wstring lamePath, flacPath;
		const std::vector<std::wstring> files;
		const std::optional<std::wstring> destFolder;
		const Target target;
		const bool delSrc;
		const bool isVbr;
		const std::wstring quality;
		const size_t numThreads;
	};

	explicit DlgRun(Opts &&opts) : BaseDialog{id::DLG_RUN},
			_opts{std::move(opts)}, _taskbar{},
			_idxNextFile{0}, _numFilesDone{0}, _errorsMutex{}, _errors{}, _stopWatch{} { }

private:
	bool on_init_dialog() override;
	void on_close() override;

	void next_file_async();
	void visual_progress(size_t numFilesDone);

	wd::ui::Static      _lblStatus{this, id::LBL_STATUS};
	wd::ui::ProgressBar _proStatus{this, id::PRO_STATUS};

	Opts _opts;
	wd::ComPtr<ITaskbarList3> _taskbar;
	std::atomic<size_t> _idxNextFile, _numFilesDone;
	std::mutex _errorsMutex;
	std::vector<std::wstring> _errors;
	wd::StopWatch _stopWatch;
};
