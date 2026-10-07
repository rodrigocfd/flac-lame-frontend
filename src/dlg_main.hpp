#pragma once
#include "lib/lib.hpp"
#include "ids.hpp"
#include "dlg_run.hpp"

class DlgMain final : public lib::ui::BaseDialog {
public:
	DlgMain()
		: BaseDialog{id::DLG_MAIN, id::ICO_BURGUNDY} { }

private:
	bool on_init_dialog() override;
	void on_destroy() override;
	bool on_get_min_max_info(MINMAXINFO &mmi) override;
	void on_size(WORD req, SIZE sz) override;
	void on_init_menu_popup(HMENU hMenu) override;
	bool on_drag_enter(const lib::Vec<lib::Str> &files) override;
	void on_drag_drop(const lib::Vec<lib::Str> &files) override;
	bool on_command(WORD cmdId, WORD code) override;
	bool on_notify(NMHDR &nm) override;

	void set_initial_number_of_threads() const;
	lib::Opt<lib::Pair<lib::IniFile, lib::Str>> try_load_ini() const;
	bool update_ui_with_ini() const;
	void save_ui_to_ini() const;
	void menu_open_files() const;
	void menu_rem_selected() const;
	void btn_dest();
	void rad_click() const;
	void btn_run();
	void lst_delete_item(const NMLISTVIEW &nmlv) const;
	void lst_header_click(const NMHEADERW &nmh);
	void add_file_to_list(lib::StrVw filePath) const;
	void update_file_count() const;
	void sort_list_files() const;
	lib::Opt<DlgRun::Opts> build_run_opts() const;

	lib::ui::ListView    _lstFiles{this, id::LST_FILES};
	lib::ui::Edit        _txtDest{this, id::TXT_DEST};
	lib::ui::Button      _btnDest{this, id::BTN_DEST};
	lib::ui::RadioButton _radMp3{this, id::RAD_MP3};
	lib::ui::RadioButton _radFlac{this, id::RAD_FLAC};
	lib::ui::RadioButton _radWav{this, id::RAD_WAV};
	lib::ui::RadioButton _radCbr{this, id::RAD_CBR};
	lib::ui::RadioButton _radVbr{this, id::RAD_VBR};
	lib::ui::ComboBox    _cmbCbr{this, id::CMB_CBR};
	lib::ui::ComboBox    _cmbVbr{this, id::CMB_VBR};
	lib::ui::ComboBox    _cmbFlac{this, id::CMB_FLAC};
	lib::ui::CheckBox    _chkDelSrc{this, id::CHK_DELSRC};
	lib::ui::ComboBox    _cmbNumThreads{this, id::CMB_NUMTHREADS};
	lib::ui::Button      _btnRun{this, id::BTN_RUN};

	lib::ui::MenuResource _mnuFiles{};
	lib::ui::ImageList    _imgList{}; // LST_FILES icons.
	lib::ui::Layout       _layout{this, 18};
	lib::ui::DropTarget   _dropTarget{};
	POINT                 _szWndOrig{}; // In screen coords, will feed MINMAXINFO.

	struct {
		int col;
		lib::ui::ListView::Sort asc;
	} _lstFilesSort{0, lib::ui::ListView::Sort::asc_i}; // State of LST_FILES sorting.

	struct ItemInfo final { // Data to each LST_FILES item.
		size_t size;
	};
};
