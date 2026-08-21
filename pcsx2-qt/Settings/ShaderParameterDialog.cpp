// SPDX-FileCopyrightText: 2002-2026 PCSX2 Dev Team
// SPDX-License-Identifier: GPL-3.0+

#include "ShaderParameterDialog.h"

#include "pcsx2/GS/Renderers/Common/GSDevice.h"
#ifdef ARMSX2_HAS_LIBRASHADER
#include "pcsx2/GS/Renderers/Common/GSShaderChainSupport.h"
#endif

#include <QtWidgets/QDialogButtonBox>
#include <QtWidgets/QFormLayout>
#include <QtWidgets/QFrame>
#include <QtWidgets/QLineEdit>
#include <QtWidgets/QLabel>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QScrollArea>
#include <QtWidgets/QSlider>
#include <QtWidgets/QVBoxLayout>

#include <algorithm>
#include <cmath>

ShaderParameterDialog::ShaderParameterDialog(QString preset_path, QWidget* parent)
	: QDialog(parent)
	, m_preset_path(std::move(preset_path))
{
	setWindowTitle(tr("Shader Parameters"));
	resize(640, 700);

#ifdef ARMSX2_HAS_LIBRASHADER
	// Blocking disk work, but bounded and off any hot path.
	for (const GSShaderChainParam& p : GSEnumerateShaderChainParams(m_preset_path.toStdString()))
	{
		m_params.push_back({QString::fromStdString(p.name), QString::fromStdString(p.description),
			p.initial, p.minimum, p.maximum, p.step});
	}
#endif

	m_values.reserve(m_params.size());
	for (const Param& p : m_params)
		m_values.push_back(p.initial);

	QVBoxLayout* outer = new QVBoxLayout(this);

	if (m_params.empty())
	{
		// No librashader, an unparseable preset and a preset with no parameters all land here.
		QLabel* empty = new QLabel(
			tr("This preset declares no adjustable parameters, or could not be read."), this);
		empty->setWordWrap(true);
		outer->addWidget(empty);
	}
	else
	{
		// Presets routinely declare 100+ parameters; guest-advanced alone is several hundred.
		QLineEdit* filter = new QLineEdit(this);
		filter->setPlaceholderText(tr("Filter parameters..."));
		filter->setClearButtonEnabled(true);
		outer->addWidget(filter);

		QScrollArea* scroll = new QScrollArea(this);
		scroll->setWidgetResizable(true);
		QWidget* body = new QWidget(scroll);
		QVBoxLayout* body_layout = new QVBoxLayout(body);
		body_layout->setSpacing(2);

		int current_section = -1;
		for (size_t i = 0; i < m_params.size(); i++)
		{
			const Param& p = m_params[i];
			const QString caption = p.description.isEmpty() ? p.name : p.description;

			if (!p.isAdjustable())
			{
				// The preset's own section heading; needs real visual weight or a long list
				// reads as unordered.
				QWidget* holder = new QWidget(body);
				QVBoxLayout* hl = new QVBoxLayout(holder);
				hl->setContentsMargins(0, 12, 0, 2);
				hl->setSpacing(2);

				QLabel* header = new QLabel(caption.trimmed(), holder);
				QFont bold = header->font();
				bold.setBold(true);
				bold.setPointSize(bold.pointSize() + 1);
				header->setFont(bold);
				header->setWordWrap(true);
				hl->addWidget(header);

				QFrame* rule = new QFrame(holder);
				rule->setFrameShape(QFrame::HLine);
				rule->setFrameShadow(QFrame::Sunken);
				hl->addWidget(rule);

				body_layout->addWidget(holder);
				m_sections.push_back({holder, caption.trimmed()});
				current_section = static_cast<int>(m_sections.size()) - 1;
				continue;
			}

			QWidget* row_widget = new QWidget(body);
			QHBoxLayout* row_layout = new QHBoxLayout(row_widget);
			row_layout->setContentsMargins(0, 0, 0, 0);

			QLabel* name_label = new QLabel(caption, row_widget);
			name_label->setWordWrap(true);
			name_label->setMinimumWidth(240);

			QSlider* slider = new QSlider(Qt::Horizontal, row_widget);
			slider->setRange(0, stepCountFor(i));
			slider->setValue(sliderIndexFor(i, m_values[i]));

			QLabel* value_label = new QLabel(formatValue(i, m_values[i]), row_widget);
			value_label->setMinimumWidth(60);
			value_label->setAlignment(Qt::AlignRight | Qt::AlignVCenter);

			row_layout->addWidget(name_label, 0);
			row_layout->addWidget(slider, 1);
			row_layout->addWidget(value_label, 0);
			body_layout->addWidget(row_widget);

			const Row row{row_widget, slider, value_label, i, current_section};
			m_rows.push_back(row);

			connect(slider, &QSlider::valueChanged, this,
				[this, row](int index) { onSliderMoved(row, index); });
		}

		body_layout->addStretch(1);
		connect(filter, &QLineEdit::textChanged, this, &ShaderParameterDialog::applyFilter);

		scroll->setWidget(body);
		outer->addWidget(scroll, 1);
	}

	QDialogButtonBox* buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
	if (!m_params.empty())
	{
		QPushButton* reset = buttons->addButton(tr("Reset All"), QDialogButtonBox::ResetRole);
		connect(reset, &QPushButton::clicked, this, &ShaderParameterDialog::resetAll);
	}
	connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::accept);
	outer->addWidget(buttons);
}

ShaderParameterDialog::~ShaderParameterDialog() = default;

int ShaderParameterDialog::stepCountFor(size_t index) const
{
	const Param& p = m_params[index];
	if (!p.isAdjustable())
		return 0;

	const float span = p.maximum - p.minimum;
	const float increment = (p.step > 0.0f && p.step <= span) ? p.step : (span / 100.0f);
	return std::clamp(static_cast<int>(std::lround(span / increment)), 1, 10000);
}

float ShaderParameterDialog::valueAt(size_t index, int slider_index) const
{
	const Param& p = m_params[index];
	if (!p.isAdjustable())
		return p.minimum;

	const int steps = stepCountFor(index);
	// Snap to the top rather than landing a hair short of the maximum.
	if (slider_index >= steps)
		return p.maximum;

	return p.minimum + (p.maximum - p.minimum) * (static_cast<float>(slider_index) / static_cast<float>(steps));
}

int ShaderParameterDialog::sliderIndexFor(size_t index, float value) const
{
	const Param& p = m_params[index];
	if (!p.isAdjustable())
		return 0;

	const float frac = (value - p.minimum) / (p.maximum - p.minimum);
	return std::clamp(static_cast<int>(std::lround(frac * stepCountFor(index))), 0, stepCountFor(index));
}

QString ShaderParameterDialog::formatValue(size_t index, float value) const
{
	const Param& p = m_params[index];
	const float span = p.maximum - p.minimum;
	const float increment = (p.step > 0.0f && p.step <= span) ? p.step : (span / 100.0f);
	// Just enough decimals to tell neighbouring steps apart.
	const int decimals = (increment >= 1.0f) ? 0 : (increment >= 0.1f) ? 1 :
	                                           (increment >= 0.01f)    ? 2 :
	                                                                     3;
	return QString::number(value, 'f', decimals);
}

void ShaderParameterDialog::applyFilter(const QString& text)
{
	const QString needle = text.trimmed();
	std::vector<bool> section_has_visible(m_sections.size(), false);

	for (const Row& row : m_rows)
	{
		const Param& p = m_params[row.param_index];
		const bool match = needle.isEmpty() ||
						   p.name.contains(needle, Qt::CaseInsensitive) ||
						   p.description.contains(needle, Qt::CaseInsensitive);
		row.container->setVisible(match);
		if (match && row.section >= 0)
			section_has_visible[static_cast<size_t>(row.section)] = true;
	}

	// Hide emptied headings, but keep them all when the filter is clear.
	for (size_t i = 0; i < m_sections.size(); i++)
		m_sections[i].container->setVisible(needle.isEmpty() || section_has_visible[i]);
}

void ShaderParameterDialog::onSliderMoved(const Row& row, int index)
{
	m_values[row.param_index] = valueAt(row.param_index, index);
	row.value_label->setText(formatValue(row.param_index, m_values[row.param_index]));
	pushValues();
}

void ShaderParameterDialog::resetAll()
{
	for (size_t i = 0; i < m_params.size(); i++)
		m_values[i] = m_params[i].initial;

	for (const Row& row : m_rows)
	{
		// Blocked so no slider pushes a partial set on the way back to its default.
		const QSignalBlocker blocker(row.slider);
		row.slider->setValue(sliderIndexFor(row.param_index, m_values[row.param_index]));
		row.value_label->setText(formatValue(row.param_index, m_values[row.param_index]));
	}

	pushValues();
}

void ShaderParameterDialog::pushValues()
{
	std::vector<std::pair<std::string, float>> params;
	params.reserve(m_params.size());
	for (size_t i = 0; i < m_params.size(); i++)
	{
		if (m_params[i].isAdjustable())
			params.emplace_back(m_params[i].name.toStdString(), m_values[i]);
	}

	// Queued for the GS thread; the preset path travels along so stale values cannot land.
	GSDevice::SetShaderChainParams(m_preset_path.toStdString(), std::move(params));
}
