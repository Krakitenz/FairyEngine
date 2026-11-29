#include "game/ui/DialogueBox.h"
#include "ui/Utf8.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace fairy::game::ui {
	namespace {
		std::vector<std::string> wrapText(const std::string& text,
			const fairy::ui::Font& font, float maxWidth) {
			std::vector<std::string> lines;
			std::string currentLine;
			std::string currentWord;

			auto appendWord = [&](const std::string& word) {
				if (word.empty()) {
					return;
				}

				const std::string candidate = currentLine.empty()
					? word : currentLine + " " + word;
				if (font.textWidth(candidate) <= maxWidth) {
					currentLine = candidate;
					return;
				}

				if (!currentLine.empty()) {
					lines.push_back(std::move(currentLine));
					currentLine.clear();
				}
				for (const fairy::ui::detail::Utf8CodePoint& codePoint
					: fairy::ui::detail::decodeUtf8(word)) {
					const std::string character = word.substr(codePoint.offset, codePoint.length);
					if (!currentLine.empty()
						&& font.textWidth(currentLine + character) > maxWidth) {
						lines.push_back(std::move(currentLine));
						currentLine.clear();
					}
					currentLine += character;
				}
			};

			for (const fairy::ui::detail::Utf8CodePoint& codePoint
				: fairy::ui::detail::decodeUtf8(text)) {
				if (codePoint.value == '\n') {
					appendWord(currentWord);
					currentWord.clear();
					lines.push_back(std::move(currentLine));
					currentLine.clear();
				}
				else if (codePoint.value == ' ' || codePoint.value == '\t'
					|| codePoint.value == '\r') {
					appendWord(currentWord);
					currentWord.clear();
				}
				else {
					currentWord.append(text, codePoint.offset, codePoint.length);
				}
			}
			appendWord(currentWord);
			if (!currentLine.empty() || lines.empty()) {
				lines.push_back(std::move(currentLine));
			}
			return lines;
		}

		std::string fitTextToWidth(const std::string& text,
			const fairy::ui::Font& font, float maxWidth) {
			if (font.textWidth(text) <= maxWidth) {
				return text;
			}

			const std::string suffix = "...";
			if (font.textWidth(suffix) > maxWidth) {
				return {};
			}

			std::string result;
			for (const fairy::ui::detail::Utf8CodePoint& codePoint
				: fairy::ui::detail::decodeUtf8(text)) {
				const std::string candidate = text.substr(0,
					codePoint.offset + codePoint.length) + suffix;
				if (font.textWidth(candidate) > maxWidth) {
					break;
				}
				result = candidate;
			}
			return result.empty() ? suffix : result;
		}
	}

	DialogueBox::DialogueBox(int width, int height, const std::string& fontPath)
		: m_width(width)
		, m_height(height)
		, m_font(fontPath, 28.0f)
		, m_text(width, height)
		, m_quads(width, height) {
		if (width <= 0 || height <= 0) {
			throw std::invalid_argument("Dialogue box dimensions must be positive");
		}
	}

	void DialogueBox::resize(int width, int height) {
		if (width <= 0 || height <= 0) {
			throw std::invalid_argument("Dialogue box dimensions must be positive");
		}
		m_width = width;
		m_height = height;
		m_text.resize(width, height);
		m_quads.resize(width, height);
		rebuildWrappedText();
	}

	void DialogueBox::setLine(const fairy::game::dialogue::DialogueLine& line) {
		if (line.text.empty()) {
			throw std::invalid_argument("Dialogue text cannot be empty");
		}
		m_line = line;
		m_hasLine = true;
		m_pageStart = 0;
		rebuildWrappedText();
	}

	bool DialogueBox::advancePage() {
		if (!m_hasLine || m_wrappedText.empty()) {
			return false;
		}
		const std::size_t visibleLines = calculateLayout().visibleLineCount;
		if (m_pageStart + visibleLines >= m_wrappedText.size()) {
			return false;
		}
		m_pageStart += visibleLines;
		return true;
	}

	void DialogueBox::draw() {
		if (!m_hasLine || m_wrappedText.empty()) {
			return;
		}

		const Layout currentLayout = calculateLayout();
		const float lineWidth = currentLayout.panelWidth - 2.0f * currentLayout.padding;
		const std::string hint = m_pageStart + currentLayout.visibleLineCount
			< m_wrappedText.size() ? "SPACE / ENTER / CLICK >" : "SPACE / ENTER / CLICK";
		const std::string fittedHint = fitTextToWidth(hint, m_font, lineWidth);

		glDisable(GL_DEPTH_TEST);
		glEnable(GL_BLEND);
		glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
		m_quads.draw(currentLayout.panelX, currentLayout.panelY,
			currentLayout.panelWidth, currentLayout.panelHeight,
			0.035f, 0.045f, 0.085f, 1.0f);
		m_quads.draw(currentLayout.panelX,
			currentLayout.panelY + currentLayout.panelHeight - 4.0f,
			currentLayout.panelWidth, 4.0f, 0.78f, 0.59f, 0.26f, 1.0f);
		m_quads.draw(currentLayout.panelX + currentLayout.padding,
			currentLayout.panelY + currentLayout.panelHeight - 10.0f,
			lineWidth, 1.0f, 0.78f, 0.59f, 0.26f, 0.48f);

		m_text.begin();
		if (!m_line.speaker.empty()) {
			const std::string speaker = fitTextToWidth(
				m_line.speaker, m_font, lineWidth);
			m_text.draw(m_font, speaker,
				currentLayout.panelX + currentLayout.padding,
				currentLayout.speakerBaseline,
				0.95f, 0.78f, 0.42f);
		}

		const std::size_t lineEnd = std::min(m_wrappedText.size(),
			m_pageStart + currentLayout.visibleLineCount);
		for (std::size_t index = m_pageStart; index < lineEnd; ++index) {
			const float baseline = currentLayout.bodyBaseline
				+ static_cast<float>(index - m_pageStart) * currentLayout.lineHeight;
			m_text.draw(m_font, m_wrappedText[index],
				currentLayout.panelX + currentLayout.padding, baseline,
				0.96f, 0.96f, 0.94f);
		}

		if (!fittedHint.empty()) {
			const float hintX = currentLayout.panelX + currentLayout.panelWidth
				- currentLayout.padding - m_font.textWidth(fittedHint);
			m_text.draw(m_font, fittedHint, hintX, currentLayout.hintBaseline,
				0.76f, 0.80f, 0.88f);
		}
		glDisable(GL_BLEND);
	}

	DialogueBox::Layout DialogueBox::calculateLayout() const {
		const float width = static_cast<float>(m_width);
		const float height = static_cast<float>(m_height);
		const float margin = std::clamp(std::min(width, height) * 0.035f,
			8.0f, 24.0f);
		const float availableHeight = std::max(1.0f, height - 2.0f * margin);
		const float desiredPanelHeight = std::clamp(height * 0.38f,
			180.0f, 320.0f);
		const float panelHeight = std::min(availableHeight, desiredPanelHeight);
		const float panelWidth = std::max(1.0f, width - 2.0f * margin);
		const float padding = std::clamp(panelWidth * 0.025f, 12.0f, 24.0f);
		const float speakerBaseline = height - margin - panelHeight
			+ padding + m_font.pixelHeight();
		const float lineHeight = m_font.lineHeight();
		const float bodyBaseline = speakerBaseline + lineHeight;
		const float hintBaseline = height - margin - padding - m_font.pixelHeight();
		const float availableTextHeight = std::max(0.0f,
			hintBaseline - bodyBaseline - m_font.pixelHeight() * 0.25f);
		const std::size_t visibleLineCount = static_cast<std::size_t>(
			std::max(1.0f, std::floor(availableTextHeight / lineHeight) + 1.0f));

		return {
			margin,
			margin,
			panelWidth,
			panelHeight,
			height - margin - panelHeight,
			padding,
			std::max(1.0f, panelWidth - 2.0f * padding),
			speakerBaseline,
			bodyBaseline,
			hintBaseline,
			lineHeight,
			visibleLineCount
		};
	}

	void DialogueBox::rebuildWrappedText() {
		m_wrappedText.clear();
		m_pageStart = 0;
		if (!m_hasLine) {
			return;
		}
		m_wrappedText = wrapText(m_line.text, m_font, calculateLayout().textWidth);
	}

}