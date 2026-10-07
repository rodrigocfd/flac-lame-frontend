#include "dlg_run.hpp"
#include "convert.hpp"
namespace str = lib::str;
namespace ui = lib::ui;
using lib::Opt;
using lib::Res;
using lib::Str;
using lib::StrVw;

bool DlgRun::on_init_dialog() {
	if (Res<void> res = _taskbar.co_create_instance(CLSID_TaskbarList); !res) [[unlikely]] {
		ui::msg_err(this, L"Internal error", L"Failed to instantiate TaskbarList:\n" + res.err_ref());
		return false;
	}
	_taskbar->SetProgressState(GetWindow(hwnd(), GW_OWNER), TBPF_NORMAL);
	_proStatus.set_range(0, _opts.files.size());
	visual_progress(0);
	_watch.restart();

	for (size_t i = 0; i < lib::min(_opts.files.size(), _opts.numThreads); ++i) {
		lib::run_new_thread([this]() -> void {
			next_file_async();
		});
	}

	return true;
}

void DlgRun::on_close() {
	// Don't call EndDialog(), so user can't close it.
}

void DlgRun::next_file_async() {
	size_t idxCurFile = 0;
	{
		lib::Mutex::Lock lock{_mutex};
		idxCurFile = _idxNextFile++;
	}
	if (idxCurFile >= _opts.files.size()) // no more files to process
		return;

	const Str &file = _opts.files[idxCurFile];
	Opt<StrVw> vwDestFolder = _opts.destFolder.map_ref<StrVw>([](const Str &s) { return s; });
	switch (_opts.target) {
	case Target::mp3:
		convert::to_mp3(_opts.lamePath, _opts.flacPath, file, vwDestFolder, _opts.delSrc, _opts.quality, _opts.isVbr);
		break;
	case Target::flac:
		convert::to_flac(_opts.lamePath, _opts.flacPath, file, vwDestFolder, _opts.delSrc, _opts.quality);
		break;
	case Target::wav:
		convert::to_wav(_opts.lamePath, _opts.flacPath, file, vwDestFolder, _opts.delSrc);
	}

	size_t numFilesDoneNow = 0;
	{
		lib::Mutex::Lock lock{_mutex};
		numFilesDoneNow = ++_numFilesDone;
	}
	if (numFilesDoneNow == _opts.files.size()) { // we're done
		ui_thread([this]() -> void {
			visual_progress(_opts.files.size());
			ui::msg_ok(this, L"File(s) finished",
				str::fmt(L"%u file(s) converted successfully in %s.", _opts.files.size(), _watch.ellapsed_fmt()));
			_taskbar->SetProgressState(GetWindow(hwnd(), GW_OWNER), TBPF_NOPROGRESS);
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
