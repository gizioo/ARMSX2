// SPDX-FileCopyrightText: 2002-2026 PCSX2 Dev Team
// SPDX-License-Identifier: GPL-3.0+

#pragma once

#include <QtWidgets/QDialog>

#include <string>
#include <utility>
#include <vector>

class QLabel;
class QLineEdit;
class QSlider;

/// Editor for a .slangp preset's `#pragma parameter` values. Values are queued for the GS
/// thread, never pushed into a live chain from here -- a chain is single-threaded.
class ShaderParameterDialog final : public QDialog
{
	/// Local mirror of GSShaderChainParam, so no librashader.h in a Qt header and the dialog
	/// still compiles without Rust.
	struct Param
	{
		QString name;
		QString description;
		float initial;
		float minimum;
		float maximum;
		float step;

		/// max <= min means a caption, not a control. Render it, never hide it: real sliders are
		/// named things like "[IMG] Contrast (squared)", so bracket-matching would hide them.
		bool isAdjustable() const { return maximum > minimum; }
	};

	Q_OBJECT

public:
	explicit ShaderParameterDialog(QString preset_path, QWidget* parent = nullptr);
	~ShaderParameterDialog() override;

private:
	/// One adjustable row. Captions become section headers instead, tracked in m_sections.
	struct Row
	{
		QWidget* container;
		QSlider* slider;
		QLabel* value_label;
		size_t param_index;
		/// Index into m_sections, or -1 above the first header.
		int section;
	};

	/// A caption parameter as a section heading -- the only grouping a preset expresses.
	struct Section
	{
		QWidget* container;
		QString title;
	};

	void onSliderMoved(const Row& row, int index);
	/// Hides non-matching rows, and any heading left with nothing under it.
	void applyFilter(const QString& text);
	void resetAll();
	void pushValues();

	/// Slider positions for [index]. A zero or nonsense step falls back to 100 buckets,
	/// capped so a pathological range cannot ask for millions of stops.
	int stepCountFor(size_t index) const;
	float valueAt(size_t index, int slider_index) const;
	int sliderIndexFor(size_t index, float value) const;
	QString formatValue(size_t index, float value) const;

	QString m_preset_path;
	/// Declaration order, never sorted: captions introduce the run below them.
	std::vector<Param> m_params;
	std::vector<Row> m_rows;
	std::vector<Section> m_sections;
	/// Parallel to m_params; pushed wholesale on every change.
	std::vector<float> m_values;
};
