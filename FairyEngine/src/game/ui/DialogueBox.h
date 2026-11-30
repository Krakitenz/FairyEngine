#pragma once

#include "game/dialogue/DialogueSequence.h"
#include "ui/Font.h"
#include "ui/TextRenderer.h"
#include "ui/UIQuadRenderer.h"
#include <cstddef>
#include <string>
#include <vector>

namespace fairy::game::ui {

	class DialogueBox {
	public:
		DialogueBox(int width, int height, const std::string& fontPath);

		void resize(int width, int height);
		void setLine(const fairy::game::dialogue::DialogueLine& line);
		bool advancePage();
		void draw();

	private:
		struct Layout {
			float panelX;
			float panelY;
			float panelWidth;
			float panelHeight;
			float panelTop;
			float padding;
			float textWidth;
			float speakerBaseline;
			float bodyBaseline;
			float hintBaseline;
			float lineHeight;
			std::size_t visibleLineCount;
		};

		Layout calculateLayout() const;
		void rebuildWrappedText();

		int m_width;
		int m_height;
		fairy::ui::Font m_font;
		fairy::ui::TextRenderer m_text;
		fairy::ui::UIQuadRenderer m_quads;
		fairy::game::dialogue::DialogueLine m_line;
		std::vector<std::string> m_wrappedText;
		std::size_t m_pageStart = 0;
		bool m_hasLine = false;
	};

}