#include "dlg_run.h"
#include "convert.h"
using std::expected;
using std::optional;
using std::vector;
using std::wstring;
namespace str = wd::str;
namespace ui = wd::ui;

bool DlgRun::on_init_dialog() {
	if (auto res = _taskbar.co_create_instance(CLSID_TaskbarList); !res) [[unlikely]] {
		ui::msg_err(this, L"Internal error", L"Failed to instantiate TaskbarList:\n" + str::fmt_err(res.error()));
		return false;
	}
	_taskbar->SetProgressState(GetWindow(hwnd(), GW_OWNER), TBPF_NORMAL);
	_proStatus.set_range(0, _opts.files.size());
	visual_progress(0);
	enable_ctrls(false, {id::PRO_STATUS}); // so wait cursor works
	set_wait_cursor(true);
	_stopWatch.restart();

	for (size_t i = 0; i < std::min(_opts.files.size(), _opts.numThreads); ++i) {
		wd::run_new_thread([this]() -> void {
			next_file_async();
		});
	}

	return true;
}

void DlgRun::on_close() {
	// Don't call EndDialog(), so user can't close it.
}

void DlgRun::next_file_async() {
	size_t idxCurFile = _idxNextFile++;
	if (idxCurFile >= _opts.files.size()) // no more files to process
		return;

	const wstring &file = _opts.files[idxCurFile];
	optional<wd::StrView> vwDestFolder = _opts.destFolder ? _opts.destFolder : std::nullopt;
	expected<void, wstring> ret{};

	switch (_opts.target) {
	case Target::mp3:
		ret = convert::to_mp3(_opts.lamePath, _opts.flacPath, file, vwDestFolder, _opts.delSrc, _opts.quality, _opts.isVbr);
		break;
	case Target::flac:
		ret = convert::to_flac(_opts.lamePath, _opts.flacPath, file, vwDestFolder, _opts.delSrc, _opts.quality);
		break;
	case Target::wav:
		ret = convert::to_wav(_opts.lamePath, _opts.flacPath, file, vwDestFolder, _opts.delSrc);
	}

	{
		std::lock_guard lock{_errorsMutex};
		if (!ret) [[unlikely]] {
			_errors.emplace_back(std::move(ret.error()));
		}
	}

	size_t numFilesDoneNow = ++_numFilesDone;
	if (numFilesDoneNow == _opts.files.size()) { // we're done
		ui_thread([this]() -> void {
			visual_progress(_opts.files.size());
			set_wait_cursor(false);

			if (_errors.empty()) [[likely]] {
				ui::msg_ok(this, L"File(s) finished",
					str::fmt(L"%u file(s) converted successfully in %s.", _opts.files.size(), _stopWatch.ellapsed_fmt()));
				_taskbar->SetProgressState(GetWindow(hwnd(), GW_OWNER), TBPF_NOPROGRESS);
			} else [[unlikely]] {
				_taskbar->SetProgressState(GetWindow(hwnd(), GW_OWNER), TBPF_ERROR);
				wstring longMsg{};
				longMsg.reserve(20 + _errors.size() * 20); // arbitrary
				longMsg = str::fmt(L"%u error(s) happened:\n\n", _errors.size());
				for (auto &&err : _errors)
					longMsg.append(err);
				ui::msg_ok(this, L"File(s) finished",
					str::fmt(L"%u file(s) converted successfully in %s.", _opts.files.size(), _stopWatch.ellapsed_fmt()));
				_taskbar->SetProgressState(GetWindow(hwnd(), GW_OWNER), TBPF_NOPROGRESS);
			}

			EndDialog(hwnd(), 0); // considers that all other threads will be already terminated
		});
	} else {
		ui_thread([this, numFilesDoneNow]() -> void {
			visual_progress(numFilesDoneNow);
		});
		next_file_async();
	}
}

void DlgRun::visual_progress(size_t numFilesDone) {
	_taskbar->SetProgressValue(GetWindow(hwnd(), GW_OWNER), numFilesDone, _opts.files.size());
	_lblStatus.set_text(str::fmt(L"Finished %u/%u file(s)...", numFilesDone, _opts.files.size()));
	_proStatus.set_pos(numFilesDone);
}
